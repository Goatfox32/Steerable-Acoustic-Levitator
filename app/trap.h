#ifndef APP_TRAP_H_
#define APP_TRAP_H_

#include <stdint.h>
#include "phase_engine.h"    /* PE_NUM_CHANNELS, PE_STEPS (no HAL inside, safe on the PC) */

typedef struct { float x, y, z; } vec3_t;   /* millimetres, origin = midpoint between bowls */

/* Phases that put a levitation trap at p.
   pos[]: transducer centres, lambda_mm: wavelength, out[]: 0-15 per channel. */
void trap_compute(const vec3_t pos[PE_NUM_CHANNELS], vec3_t p,
                  float lambda_mm, uint8_t out[PE_NUM_CHANNELS]);

#endif /* APP_TRAP_H_ */
