#include "log.h"
#include "app_tasks.h"
#include "usart.h"
#include "semphr.h"
#include <stdio.h>
#include <stdarg.h>

static SemaphoreHandle_t s_mutex;   /* one task on the UART at a time */
static SemaphoreHandle_t s_done;    /* given by the TX-complete interrupt */

void log_init(void)
{
	s_mutex = xSemaphoreCreateMutex();
	s_done  = xSemaphoreCreateBinary();
	if (s_mutex == NULL || s_done == NULL) app_fatal();
}

void log_printf(const char *fmt, ...)
{
	static char buf[128];                        /* shared, but only used while holding the mutex */

	xSemaphoreTake(s_mutex, portMAX_DELAY);

	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);

	if (n > 0) {
		if (n >= (int)sizeof buf) n = sizeof buf - 1;              /* too long: send it truncated */
		if (HAL_UART_Transmit_IT(&huart3, (uint8_t *)buf, (uint16_t)n) == HAL_OK) {
			xSemaphoreTake(s_done, pdMS_TO_TICKS(50));             /* sleep until sent; 128 B = 11 ms */
		}
	}

	xSemaphoreGive(s_mutex);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart != &huart3) return;
	BaseType_t woken = pdFALSE;
	xSemaphoreGiveFromISR(s_done, &woken);
	portYIELD_FROM_ISR(woken);
}
