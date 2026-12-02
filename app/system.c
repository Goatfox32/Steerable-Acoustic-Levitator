#include "system.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

static volatile sys_state_t s_state = SYS_BOOT;
static volatile fault_t     s_fault = FAULT_NONE;
static volatile bool        s_estop_latched = false;

/* A_EN (PB8) and B_EN (PB9) are both on port B, so one store switches both boards */
static inline void enables_on(void)  { A_EN_GPIO_Port->BSRR = A_EN_Pin | B_EN_Pin; }
static inline void enables_off(void) { A_EN_GPIO_Port->BSRR = (uint32_t)(A_EN_Pin | B_EN_Pin) << 16; }

void sys_boot_result(bool engine_ok)
{
	/* Scheduler not running yet: plain writes, no critical section needed */
	enables_off();
	if (engine_ok) {
		s_state = SYS_IDLE;
	} else {
		s_fault = FAULT_ENGINE;
		s_state = SYS_FAULT;
	}
}

bool sys_arm(void)
{
	bool ok = false;
	taskENTER_CRITICAL();
	if (s_state == SYS_IDLE && !s_estop_latched) {
		s_state = SYS_HOLDING;
		enables_on();
		ok = true;
	}
	taskEXIT_CRITICAL();
	return ok;
}

void sys_disarm(void)
{
	taskENTER_CRITICAL();
	enables_off();
	if (s_state == SYS_HOLDING || s_state == SYS_MOVING) s_state = SYS_IDLE;
	taskEXIT_CRITICAL();
}

void sys_fault(fault_t why)
{
	taskENTER_CRITICAL();
	enables_off();
	s_state = SYS_FAULT;
	if (s_fault == FAULT_NONE) s_fault = why;   /* keep the FIRST cause */
	taskEXIT_CRITICAL();
}

bool sys_reset(void)
{
	bool ok = false;
	taskENTER_CRITICAL();
	if (s_state == SYS_FAULT &&
	    HAL_GPIO_ReadPin(ESTOP_GPIO_Port, ESTOP_Pin) == GPIO_PIN_RESET) {   /* button released */
		s_estop_latched = false;
		s_fault = FAULT_NONE;
		s_state = SYS_IDLE;                      /* never straight back to HOLDING */
		ok = true;
	}
	taskEXIT_CRITICAL();
	return ok;
}

void sys_set_moving(bool moving)
{
	taskENTER_CRITICAL();
	if (moving && s_state == SYS_HOLDING)       s_state = SYS_MOVING;
	else if (!moving && s_state == SYS_MOVING)  s_state = SYS_HOLDING;
	taskEXIT_CRITICAL();                        /* any other state: no change */
}

void sys_estop_isr(void)
{
	enables_off();               /* hardware safe FIRST: one store, ~tens of ns */
	s_estop_latched = true;      /* sys_arm() now refuses, even before SafetyTask runs */
}

sys_state_t sys_get_state(void) { return s_state; }
fault_t     sys_get_fault(void) { return s_fault; }

const char *sys_state_name(sys_state_t s)
{
	static const char *const names[] = { "BOOT", "IDLE", "HOLDING", "MOVING", "FAULT" };
	return ((unsigned)s < 5u) ? names[s] : "?";
}
