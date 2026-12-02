#include <stdio.h>
#include <math.h>
#include "geometry.h"

#define PI 3.14159265f

static vec3_t pos[PE_NUM_CHANNELS];
static float  lambda;

/* |pressure| at r: sum of every transducer's 40 kHz wave as a phasor.
   Point sources, 1/d spreading, fundamental only (the transducers filter out
   the square wave's harmonics). Not exact, but phase is what sets the node. */
static float pressure(vec3_t r, const uint8_t q[])
{
	float k = 2.0f * PI / lambda;
	float re = 0.0f, im = 0.0f;

	for (int i = 0; i < PE_NUM_CHANNELS; i++) {
		if (q[i] == PE_OFF) continue;
		float dx = r.x - pos[i].x, dy = r.y - pos[i].y, dz = r.z - pos[i].z;
		float d  = sqrtf(dx * dx + dy * dy + dz * dz);
		float ph = -(k * d + 2.0f * PI * q[i] / PE_STEPS);   /* travel lag + drive delay */
		re += cosf(ph) / d;
		im += sinf(ph) / d;
	}
	return sqrtf(re * re + im * im);
}

/* Put a trap at t, scan |p| along z within +/-2 mm of it, report the minimum */
static void scan_z(vec3_t t)
{
	uint8_t q[PE_NUM_CHANNELS];
	trap_compute(pos, t, lambda, q);

	float best_z = 0.0f, best_p = 1e9f, peak = 0.0f;
	for (int n = -100; n <= 100; n++) {              /* 0.02 mm steps */
		float z = t.z + 0.02f * n;
		float p = pressure((vec3_t){ t.x, t.y, z }, q);
		if (p < best_p) { best_p = p; best_z = z; }
		if (p > peak)   peak = p;
	}
	printf("target (%5.2f,%5.2f,%5.2f): node z = %6.2f  error %+5.2f mm  node/peak %.3f\n",
	       t.x, t.y, t.z, best_z, best_z - t.z, best_p / peak);
}

int main(void)
{
	geom_build(pos);
	lambda = 343.0f / 39940.8f * 1000.0f;

	scan_z((vec3_t){ 0, 0,  0 });   /* centre */
	scan_z((vec3_t){ 0, 0,  1 });   /* up: the sign test */
	scan_z((vec3_t){ 0, 0, -1 });   /* down */
	scan_z((vec3_t){ 0, 0,  5 });   /* farther than one node spacing */
	scan_z((vec3_t){ 3, 2,  1 });   /* off axis: uses dx, dy, dz */
	return 0;
}
