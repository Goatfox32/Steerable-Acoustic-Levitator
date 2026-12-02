#include "command.h"
#include "log.h"
#include "system.h"
#include "motion.h"
#include "app_tasks.h"
#include "usart.h"
#include "stream_buffer.h"
#include "joystick.h"
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define RX_DMA_LEN  64      /* one DMA reception */
#define LINE_MAX    64      /* longest accepted command */

static uint8_t              s_rx_dma[RX_DMA_LEN];
static StreamBufferHandle_t s_rx_sb;          /* ISR -> CommandTask byte pipe */
static volatile uint32_t    s_rx_dropped;     /* bytes lost because the pipe was full */
static volatile uint32_t    s_rx_errors;      /* UART noise/framing/overrun errors */

/* ---------- receive: DMA + idle-line interrupt, no polling ---------- */
static void rx_start(void)
{
	if (HAL_UARTEx_ReceiveToIdle_DMA(&huart3, s_rx_dma, RX_DMA_LEN) == HAL_OK) {
		__HAL_DMA_DISABLE_IT(huart3.hdmarx, DMA_IT_HT);   /* only want idle/full events */
	}
}

/* Line went quiet (idle) or buffer full: hand the bytes to the task, re-arm */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
	if (huart != &huart3) return;
	BaseType_t woken = pdFALSE;
	size_t sent = xStreamBufferSendFromISR(s_rx_sb, s_rx_dma, size, &woken);
	if (sent < size) s_rx_dropped += size - sent;     /* never block in an ISR: count and move on */
	rx_start();
	portYIELD_FROM_ISR(woken);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if (huart != &huart3) return;
	s_rx_errors++;
	HAL_UART_AbortReceive(&huart3);                   /* clear the error state, then listen again */
	rx_start();
}

/* ---------- commands ---------- */
static bool armed(void)
{
	sys_state_t s = sys_get_state();
	return s == SYS_HOLDING || s == SYS_MOVING;
}

static void cmd_goto(char **save)
{
	float v[3];
	for (int i = 0; i < 3; i++) {
		char *tok = strtok_r(NULL, " \t", save);
		if (tok == NULL) { log_printf("ERR usage: GOTO x y z (mm)\r\n"); return; }
		char *end;
		v[i] = strtof(tok, &end);
		if (end == tok || *end != '\0') { log_printf("ERR bad number '%s'\r\n", tok); return; }
	}
	if (strtok_r(NULL, " \t", save) != NULL) { log_printf("ERR usage: GOTO x y z (mm)\r\n"); return; }

	if (!armed())                                          log_printf("ERR not armed\r\n");
	else if (!motion_set_target((vec3_t){ v[0], v[1], v[2] })) log_printf("ERR outside workspace\r\n");
	else                                                    log_printf("OK\r\n");
}

static void cmd_status(void)
{
	vec3_t p = motion_get_pos();
	log_printf("%s fault %d pos %ld %ld %ld um motion %lu us rxerr %lu drop %lu\r\n",
	           sys_state_name(sys_get_state()), (int)sys_get_fault(),
	           (long)(p.x * 1000.0f), (long)(p.y * 1000.0f), (long)(p.z * 1000.0f),
	           (unsigned long)motion_max_us(),
	           (unsigned long)s_rx_errors, (unsigned long)s_rx_dropped);
}

static void cmd_joy(char **save)
{
	char *arg = strtok_r(NULL, " \t", save);
	if (arg == NULL) {                                   /* JOY alone: show raw readings */
		uint16_t x, y; bool up, down;
		joy_read(&x, &y, &up, &down);
		log_printf("JOY %s x %u y %u up %d down %d\r\n",
		           joy_is_enabled() ? "on" : "off", x, y, up, down);
		return;
	}
	for (char *p = arg; *p; p++) *p = (char)toupper((unsigned char)*p);

	if      (strcmp(arg, "ON")  == 0) log_printf(joy_enable(true) ? "OK\r\n" : "ERR stick not centred or not connected\r\n");
	else if (strcmp(arg, "OFF") == 0) { joy_enable(false); log_printf("OK\r\n"); }
	else                              log_printf("ERR usage: JOY | JOY ON | JOY OFF\r\n");
}

static void cmd_speed(char **save)
{
	char *tok = strtok_r(NULL, " \t", save);
	if (tok == NULL) { log_printf("SPEED %ld mm/s\r\n", (long)motion_get_speed()); return; }
	char *end;
	float v = strtof(tok, &end);
	if (end == tok || *end != '\0') log_printf("ERR bad number '%s'\r\n", tok);
	else if (!motion_set_speed(v))  log_printf("ERR speed must be 1 to %d mm/s\r\n", (int)MOTION_SPEED_MAX);
	else                            log_printf("OK\r\n");
}

static void execute(char *line)
{
	char *save;
	char *cmd = strtok_r(line, " \t", &save);
	if (cmd == NULL) return;                                  /* blank line */
	for (char *p = cmd; *p; p++) *p = (char)toupper((unsigned char)*p);

	if      (strcmp(cmd, "PING")   == 0) log_printf("PONG\r\n");
	else if (strcmp(cmd, "ARM")    == 0) log_printf(sys_arm()   ? "OK\r\n" : "ERR not IDLE or e-stop latched\r\n");
	else if (strcmp(cmd, "DISARM") == 0) { sys_disarm(); log_printf("OK\r\n"); }
	else if (strcmp(cmd, "RESET")  == 0) log_printf(sys_reset() ? "OK\r\n" : "ERR not in FAULT or e-stop still pressed\r\n");
	else if (strcmp(cmd, "GOTO")   == 0) cmd_goto(&save);
	else if (strcmp(cmd, "STATUS") == 0) cmd_status();
	else if (strcmp(cmd, "JOY")    == 0) cmd_joy(&save);
	else if (strcmp(cmd, "SPEED")  == 0) cmd_speed(&save);
	else                                 log_printf("ERR unknown command '%s'\r\n", cmd);
}

void command_init(void)
{
	s_rx_sb = xStreamBufferCreate(256, 1);
	if (s_rx_sb == NULL) app_fatal();
}

void command_task(void *arg)
{
	(void)arg;
	static char line[LINE_MAX + 1];
	size_t len = 0;
	bool   too_long = false;

	rx_start();
	log_printf("READY\r\n");

	for (;;) {
		uint8_t c;
		size_t got = xStreamBufferReceive(s_rx_sb, &c, 1, pdMS_TO_TICKS(200));
		app_checkin(ALIVE_COMMAND);
		if (got != 1) continue;                   /* timeout: nothing typed, just checked in */

		if (c == '\r' || c == '\n') {                 /* end of line: run it */
			if (too_long)      log_printf("ERR line too long\r\n");
			else if (len > 0) { line[len] = '\0'; execute(line); }
			len = 0;
			too_long = false;
		} else if (c == '\b' || c == 0x7F) {         /* backspace / delete: remove last char */
			if (len > 0) len--;
		} else if (c < 0x20 || c > 0x7E) {
			/* control characters and noise bytes: ignore */
		} else if (len < LINE_MAX) {
			line[len++] = (char)c;
		} else {
			too_long = true;                          /* keep reading, discard until end of line */
		}
	}
}
