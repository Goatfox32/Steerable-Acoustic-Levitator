#include "motion.h"
#include "geometry.h"
#include "phase_engine.h"
#include "system.h"
#include "debug.h"
#include "app_tasks.h"
#include "queue.h"
#include <math.h>

#define MOTION_PERIOD_MS   5                                        /* 200 Hz */
#define MOTION_SPEED_DEFAULT  20.0f     /* mm/s at boot */
#define MOTION_ACCEL_MMPS2    200.0f    /* mm/s^2: reaches 20 mm/s in 0.1 s */

static volatile float s_vmax = MOTION_SPEED_DEFAULT;
static float          s_v;              /* current speed along the path (MotionTask only) */

bool motion_set_speed(float mmps)
{
	if (!(mmps >= 1.0f && mmps <= MOTION_SPEED_MAX)) return false;   /* also rejects NaN */
	s_vmax = mmps;
	return true;
}

float motion_get_speed(void) { return s_vmax; }

#define LAMBDA_MM          (343.0f / 39940.8f * 1000.0f)

static const vec3_t HOME = { 0.0f, 0.0f, 0.0f };

static vec3_t        s_tx[PE_NUM_CHANNELS];   /* transducer positions */
static QueueHandle_t s_target_q;              /* mailbox: length 1, newest target wins */
static vec3_t        s_cur;                   /* trap position now */
static uint32_t      s_max_cycles;

void motion_init(void)
{
	geom_build(s_tx);
	s_target_q = xQueueCreate(1, sizeof(vec3_t));
	if (s_target_q == NULL) app_fatal();
}

bool motion_set_target(vec3_t t)
{
	/* Written as !(inside) so NaN is rejected too: every comparison with NaN is false */
	if (!(fabsf(t.x) <= LIMIT_XY_MM && fabsf(t.y) <= LIMIT_XY_MM && fabsf(t.z) <= LIMIT_Z_MM)) {
		return false;
	}
	xQueueOverwrite(s_target_q, &t);
	return true;
}

vec3_t motion_get_pos(void)
{
	taskENTER_CRITICAL();
	vec3_t p = s_cur;            /* 3 floats: copy them as one unit */
	taskEXIT_CRITICAL();
	return p;
}

uint32_t motion_max_us(void) { return s_max_cycles / 216u; }

static bool same(vec3_t a, vec3_t b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

/* Move at most max_mm from cur toward tgt; returns tgt exactly when close enough */
static vec3_t step_toward(vec3_t cur, vec3_t tgt, float max_mm)
{
	float dx = tgt.x - cur.x, dy = tgt.y - cur.y, dz = tgt.z - cur.z;
	float d  = sqrtf(dx * dx + dy * dy + dz * dz);
	if (d <= max_mm) return tgt;
	float k = max_mm / d;
	return (vec3_t){ cur.x + dx * k, cur.y + dy * k, cur.z + dz * k };
}

static void set_cur(vec3_t p)
{
	taskENTER_CRITICAL();
	s_cur = p;
	taskEXIT_CRITICAL();
}

/* Compute and load the trap at p. DBG pin high for the whole update (scope-able). */
static void load_trap(vec3_t p)
{
	static uint8_t ph[PE_NUM_CHANNELS];      /* static: only this task uses it, keeps stack small */
	uint32_t t0 = dbg_cycles();
	DBG_HIGH();
	trap_compute(s_tx, p, LAMBDA_MM, ph);
	if (pe_set_phases(ph) != 0) sys_fault(FAULT_ENGINE);
	DBG_LOW();
	uint32_t dt = dbg_cycles() - t0;
	if (dt > s_max_cycles) s_max_cycles = dt;
}

void motion_task(void *arg)
{
	(void)arg;
	vec3_t target = HOME;
	set_cur(HOME);
	load_trap(HOME);                         /* home trap ready before anyone can ARM */

	TickType_t last = xTaskGetTickCount();
	for (;;) {
		vTaskDelayUntil(&last, pdMS_TO_TICKS(MOTION_PERIOD_MS));
		app_checkin(ALIVE_MOTION);

		vec3_t t;
		bool new_target = (xQueueReceive(s_target_q, &t, 0) == pdTRUE);   /* 0 = don't wait */
		sys_state_t st  = sys_get_state();

		if (st != SYS_HOLDING && st != SYS_MOVING) {
			/* Not armed: targets are ignored, trap parked at home for the next ARM */
			if (!same(s_cur, HOME)) {
				target = HOME;
				set_cur(HOME);
				load_trap(HOME);
			}
			continue;
		}

		if (new_target) target = t;

		if (!same(s_cur, target)) {
			const float dt = MOTION_PERIOD_MS / 1000.0f;
			float dx = target.x - s_cur.x, dy = target.y - s_cur.y, dz = target.z - s_cur.z;
			float d  = sqrtf(dx * dx + dy * dy + dz * dz);              /* distance left */

			float v_stop = sqrtf(2.0f * MOTION_ACCEL_MMPS2 * d);        /* fastest speed that can still stop in d */
			s_v = fminf(s_v + MOTION_ACCEL_MMPS2 * dt, fminf(s_vmax, v_stop));

			vec3_t next = step_toward(s_cur, target, s_v * dt);

			set_cur(next);
			load_trap(next);
			sys_set_moving(true);
		} else {
			sys_set_moving(false);
		}
	}
}
