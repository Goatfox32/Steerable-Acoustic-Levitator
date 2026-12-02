#ifndef APP_MOTION_H_
#define APP_MOTION_H_

#include <stdbool.h>
#include <stdint.h>
#include "trap.h"

#define LIMIT_XY_MM        8.0f
#define LIMIT_Z_MM         16.0f
#define MOTION_SPEED_MAX   50.0f        /* mm/s, highest value SPEED accepts */

bool     motion_set_speed(float mmps); /* false = outside 1..MOTION_SPEED_MAX */
float    motion_get_speed(void);

void     motion_init(void);            /* before the scheduler: geometry + mailbox */
void     motion_task(void *arg);       /* 200 Hz */
bool     motion_set_target(vec3_t t);  /* false = outside the workspace, ignored */
vec3_t   motion_get_pos(void);         /* where the trap is now (mm) */
uint32_t motion_max_us(void);          /* worst trap update time so far */

#endif /* APP_MOTION_H_ */
