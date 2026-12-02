#include <stdio.h>
#include "geometry.h"

int main(void)
{
	static vec3_t pos[PE_NUM_CHANNELS];
	geom_build(pos);

	float lambda = 343.0f / 39940.8f * 1000.0f;
	uint8_t q[PE_NUM_CHANNELS];

	trap_compute(pos, (vec3_t){ 0, 0, 0 }, lambda, q);
	for (int ch = 0; ch < PE_NUM_CHANNELS; ch++) {
		printf("%2u%s", q[ch], (ch % 18 == 17) ? "\n" : " ");
	}

	printf("A0 (%.2f, %.2f, %.2f)  B0 (%.2f, %.2f, %.2f)\n",
	       pos[0].x, pos[0].y, pos[0].z, pos[36].x, pos[36].y, pos[36].z);
	return 0;
}
