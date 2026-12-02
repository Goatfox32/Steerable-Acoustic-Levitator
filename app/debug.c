#include "debug.h"
#include "usart.h"     /* huart3 = ST-LINK virtual COM port */
#include <stdio.h>

void dbg_init(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  /* power up the DWT/ITM trace block */
	DWT->LAR = 0xC5ACCE55;                           /* Cortex-M7: unlock DWT registers */
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             /* start counting CPU cycles */

	setvbuf(stdout, NULL, _IONBF, 0);                /* send each printf immediately */
}

/* printf ends up here. Overrides the weak _write in syscalls.c. */
int _write(int file, char *ptr, int len)
{
	(void)file;
	HAL_UART_Transmit(&huart3, (uint8_t *)ptr, (uint16_t)len, 100);
	return len;
}
