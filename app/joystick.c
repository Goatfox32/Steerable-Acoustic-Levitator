#include "joystick.h"
#include "motion.h"
#include "system.h"
#include "app_tasks.h"
#include "main.h"
#include "adc.h"

#define JOY_PERIOD_MS   20          /* 50 Hz */
#define JOY_DEADZONE    300         /* ADC counts (of 4095) ignored around centre, ~7 % */
#define JOY_Z_FRACTION  0.6f        /* buttons move z at 60 % of SPEED */
#define JOY_X_SIGN      (+1.0f)     /* set to -1 if the bead moves the wrong way */
#define JOY_Y_SIGN      (+1.0f)
#define JOY_CENTRE_MIN  1500        /* a centred stick must read inside this range */
#define JOY_CENTRE_MAX  2600

static volatile uint16_t s_adc[2];          /* [0] = X (PA4), [1] = Y (PA5), written by DMA */
static volatile bool     s_adc_ok;
static volatile bool     s_enabled;
static volatile int32_t  s_cx, s_cy;        /* centre, captured at JOY ON */

void joy_init(void)
{
	s_adc_ok = (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)s_adc, 2) == HAL_OK);
	if (s_adc_ok) {
		/* We only ever read the latest values: no interrupt per conversion */
		__HAL_DMA_DISABLE_IT(hadc1.DMA_Handle, DMA_IT_TC | DMA_IT_HT);
	}
}

void joy_read(uint16_t *x, uint16_t *y, bool *up, bool *down)
{
	*x    = s_adc[0];
	*y    = s_adc[1];
	*up   = HAL_GPIO_ReadPin(BTN_UP_GPIO_Port,   BTN_UP_Pin)   == GPIO_PIN_RESET;   /* pressed = low */
	*down = HAL_GPIO_ReadPin(BTN_DOWN_GPIO_Port, BTN_DOWN_Pin) == GPIO_PIN_RESET;
}

bool joy_is_enabled(void) { return s_enabled; }

bool joy_enable(bool on)
{
	if (!on) { s_enabled = false; return true; }
	if (!s_adc_ok) return false;

	int32_t x = s_adc[0], y = s_adc[1];
	if (x < JOY_CENTRE_MIN || x > JOY_CENTRE_MAX || y < JOY_CENTRE_MIN || y > JOY_CENTRE_MAX) {
		return false;            /* stick held over, or not connected: refuse */
	}
	s_cx = x;
	s_cy = y;
	s_enabled = true;
	return true;
}

/* Raw reading -> -1..+1, zero inside the dead zone, no jump at its edge */
static float axis(int32_t raw, int32_t centre)
{
	int32_t d = raw - centre;
	if (d > -JOY_DEADZONE && d < JOY_DEADZONE) return 0.0f;

	float v = (d > 0) ? (float)(d - JOY_DEADZONE) / (float)(4095 - centre - JOY_DEADZONE)
	                  : (float)(d + JOY_DEADZONE) / (float)(centre - JOY_DEADZONE);
	if (v >  1.0f) v =  1.0f;
	if (v < -1.0f) v = -1.0f;
	return v;
}

static float clampf(float v, float lim)
{
	if (v >  lim) return  lim;
	if (v < -lim) return -lim;
	return v;
}

void joy_task(void *arg)
{
	(void)arg;
	const float dt   = JOY_PERIOD_MS / 1000.0f;
	vec3_t      tgt  = motion_get_pos();
	TickType_t  last = xTaskGetTickCount();

	for (;;) {
		vTaskDelayUntil(&last, pdMS_TO_TICKS(JOY_PERIOD_MS));
		app_checkin(ALIVE_JOY);

		sys_state_t st = sys_get_state();
		if (st == SYS_FAULT) s_enabled = false;            /* any fault drops joystick control */
		bool armed = (st == SYS_HOLDING || st == SYS_MOVING);

		float vx = 0.0f, vy = 0.0f, vz = 0.0f;
		if (s_enabled && armed) {
			uint16_t x, y; bool up, down;
			joy_read(&x, &y, &up, &down);
			float vmax = motion_get_speed();
			vx = JOY_X_SIGN * vmax * axis(x, s_cx);
			vy = JOY_Y_SIGN * vmax * axis(y, s_cy);
			if (up != down) vz = (up ? 1.0f : -1.0f) * JOY_Z_FRACTION * vmax;
		}

		if (vx == 0.0f && vy == 0.0f && vz == 0.0f) {
			tgt = motion_get_pos();     /* stick idle: follow the trap, so GOTO still works */
			continue;
		}

		tgt.x = clampf(tgt.x + vx * dt, LIMIT_XY_MM);      /* stop at the edge, don't get rejected */
		tgt.y = clampf(tgt.y + vy * dt, LIMIT_XY_MM);
		tgt.z = clampf(tgt.z + vz * dt, LIMIT_Z_MM);
		motion_set_target(tgt);
	}
}
