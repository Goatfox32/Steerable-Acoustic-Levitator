#include "trap.h"
#include <math.h>

void trap_compute(const vec3_t pos[PE_NUM_CHANNELS], vec3_t p,
                  float lambda_mm, uint8_t out[PE_NUM_CHANNELS])
{
	const float steps_per_mm = (float)PE_STEPS / lambda_mm;

	for (int i = 0; i < PE_NUM_CHANNELS; i++) {
		float dx = p.x - pos[i].x;
		float dy = p.y - pos[i].y;
		float dz = p.z - pos[i].z;
		float d  = sqrtf(dx * dx + dy * dy + dz * dz);       /* path length, mm */

		float s = -d * steps_per_mm;                         /* farther = fire earlier */
		if (i >= PE_NUM_CHANNELS / 2) s += PE_STEPS / 2;     /* board B: +180 deg -> trap */

		int q = (int)floorf(s + 0.5f);                       /* round to nearest step */
		q %= PE_STEPS;
		if (q < 0) q += PE_STEPS;                            /* C's % can be negative */
		out[i] = (uint8_t)q;
	}
}
