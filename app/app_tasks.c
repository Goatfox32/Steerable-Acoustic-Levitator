#include "app_tasks.h"
#include "main.h"
#include "iwdg.h"
#include <stdio.h>

#include "system.h"
#include "motion.h"
#include "log.h"
#include "command.h"
#include "event_groups.h"
#include "joystick.h"

static TaskHandle_t s_safety_task = NULL;

static EventGroupHandle_t s_alive;

void app_checkin(uint32_t bit) { xEventGroupSetBits(s_alive, bit); }

/* ---------- Report task: 1 Hz heartbeat ---------- */
static void report_task(void *arg)
{
	(void)arg;
	TickType_t last = xTaskGetTickCount();
	sys_state_t last_state = SYS_BOOT;

	for (;;) {
		vTaskDelayUntil(&last, pdMS_TO_TICKS(1000));   /* exactly 1 s apart, no drift */

		EventBits_t alive = xEventGroupGetBits(s_alive);
		if ((alive & ALIVE_ALL) == ALIVE_ALL) {
			xEventGroupClearBits(s_alive, ALIVE_ALL);
			HAL_IWDG_Refresh(&hiwdg);                  /* everyone checked in: feed */
		} else {
			sys_fault(FAULT_TASK);                     /* drivers off NOW */
			log_printf("WATCHDOG: missing 0x%lx, resetting\r\n",
			           (unsigned long)(ALIVE_ALL & ~alive));
			/* no refresh: IWDG resets the board within 3 s */
		}

		HAL_GPIO_TogglePin(LD1_GPIO_Port, LD1_Pin);

		sys_state_t st = sys_get_state();
		if (st != last_state) {
			log_printf("STATE %s\r\n", sys_state_name(st));
			last_state = st;
		}
	}
}

/* ---------- Safety task: turns an e-stop into a FAULT ---------- */
static void safety_task(void *arg)
{
	(void)arg;
	for (;;) {
		if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(200)) > 0) {   /* >0 = e-stop, 0 = timeout */
			sys_fault(FAULT_ESTOP);
		}
		app_checkin(ALIVE_SAFETY);
	}
}

/* HAL calls this from EXTI15_10_IRQHandler (priority 5) */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin != ESTOP_Pin) return;

	sys_estop_isr();                               /* drivers off + latch, before anything else */

	if (s_safety_task != NULL) {                   /* NULL if pressed before the scheduler started */
		BaseType_t woken = pdFALSE;
		vTaskNotifyGiveFromISR(s_safety_task, &woken);
		portYIELD_FROM_ISR(woken);                 /* switch straight to SafetyTask on ISR exit */
	}
}


void app_tasks_create(void)
{
	s_alive = xEventGroupCreate();
	if (s_alive == NULL) app_fatal();

	log_init();        /* mutex + semaphore, before any task can log */
	command_init();    /* RX stream buffer, before the UART can receive */

	BaseType_t ok = xTaskCreate(safety_task, "safety", 256, NULL, PRIO_SAFETY, &s_safety_task);
	if (ok != pdPASS) app_fatal();

	motion_init();
	ok = xTaskCreate(motion_task, "motion", 512, NULL, PRIO_MOTION, NULL);
	if (ok != pdPASS) app_fatal();

	ok = xTaskCreate(command_task, "command", 512, NULL, PRIO_COMMAND, NULL);
	if (ok != pdPASS) app_fatal();

	joy_init();
	ok = xTaskCreate(joy_task, "joy", 512, NULL, PRIO_JOY, NULL);
	if (ok != pdPASS) app_fatal();

	ok = xTaskCreate(report_task, "report", 512, NULL, PRIO_REPORT, NULL);
	if (ok != pdPASS) app_fatal();

}

void app_fatal(void)
{
	taskDISABLE_INTERRUPTS();
	A_EN_GPIO_Port->BSRR = (uint32_t)A_EN_Pin << 16;   /* drivers silent first */
	B_EN_GPIO_Port->BSRR = (uint32_t)B_EN_Pin << 16;
	for (;;) { }   /* deliberate halt: IWDG is no longer fed -> clean reset within 3 s */
}
