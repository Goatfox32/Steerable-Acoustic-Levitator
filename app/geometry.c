#include "geometry.h"

/* Bottom-bowl face centres (mm), trap centre at origin. */
const vec3_t g_bowl_hole[GEOM_HOLES] = {
	{  10.359f,    5.981f,  -58.795f },  /*  0  ring 1  az  30 */
	{   0.000f,   11.962f,  -58.795f },  /*  1  ring 1  az  90 */
	{ -10.359f,    5.981f,  -58.795f },  /*  2  ring 1  az 150 */
	{ -10.359f,   -5.981f,  -58.795f },  /*  3  ring 1  az 210 */
	{  -0.000f,  -11.962f,  -58.795f },  /*  4  ring 1  az 270 */
	{  10.359f,   -5.981f,  -58.795f },  /*  5  ring 1  az 330 */
	{  23.444f,    0.000f,  -55.230f },  /*  6  ring 2  az   0 */
	{  20.303f,   11.722f,  -55.230f },  /*  7  ring 2  az  30 */
	{  11.722f,   20.303f,  -55.230f },  /*  8  ring 2  az  60 */
	{   0.000f,   23.444f,  -55.230f },  /*  9  ring 2  az  90 */
	{ -11.722f,   20.303f,  -55.230f },  /* 10  ring 2  az 120 */
	{ -20.303f,   11.722f,  -55.230f },  /* 11  ring 2  az 150 */
	{ -23.444f,    0.000f,  -55.230f },  /* 12  ring 2  az 180 */
	{ -20.303f,  -11.722f,  -55.230f },  /* 13  ring 2  az 210 */
	{ -11.722f,  -20.303f,  -55.230f },  /* 14  ring 2  az 240 */
	{  -0.000f,  -23.444f,  -55.230f },  /* 15  ring 2  az 270 */
	{  11.722f,  -20.303f,  -55.230f },  /* 16  ring 2  az 300 */
	{  20.303f,  -11.722f,  -55.230f },  /* 17  ring 2  az 330 */
	{  33.984f,    0.000f,  -49.448f },  /* 18  ring 3  az   0 */
	{  31.935f,   11.623f,  -49.448f },  /* 19  ring 3  az  20 */
	{  26.034f,   21.845f,  -49.448f },  /* 20  ring 3  az  40 */
	{  16.992f,   29.431f,  -49.448f },  /* 21  ring 3  az  60 */
	{   5.901f,   33.468f,  -49.448f },  /* 22  ring 3  az  80 */
	{  -5.901f,   33.468f,  -49.448f },  /* 23  ring 3  az 100 */
	{ -16.992f,   29.431f,  -49.448f },  /* 24  ring 3  az 120 */
	{ -26.034f,   21.845f,  -49.448f },  /* 25  ring 3  az 140 */
	{ -31.935f,   11.623f,  -49.448f },  /* 26  ring 3  az 160 */
	{ -33.984f,    0.000f,  -49.448f },  /* 27  ring 3  az 180 */
	{ -31.935f,  -11.623f,  -49.448f },  /* 28  ring 3  az 200 */
	{ -26.034f,  -21.845f,  -49.448f },  /* 29  ring 3  az 220 */
	{ -16.992f,  -29.431f,  -49.448f },  /* 30  ring 3  az 240 */
	{  -5.901f,  -33.468f,  -49.448f },  /* 31  ring 3  az 260 */
	{   5.901f,  -33.468f,  -49.448f },  /* 32  ring 3  az 280 */
	{  16.992f,  -29.431f,  -49.448f },  /* 33  ring 3  az 300 */
	{  26.034f,  -21.845f,  -49.448f },  /* 34  ring 3  az 320 */
	{  31.935f,  -11.623f,  -49.448f },  /* 35  ring 3  az 340 */
};

/* Which hole (index into g_bowl_hole) each channel's wire goes into.
   Viewed from above, FRONT = +Y = notch,
   each ring clockwise from the front. OUTn on A sits directly above OUTn on B.
   Top bowl is flipped about Y, so its hole numbers run the other way.
   Fix wiring mistakes here, not with a soldering iron. */
static const uint8_t s_hole_of[PE_NUM_CHANNELS] = {
	/* board A (top)    ring 1 */  1, 2, 3, 4, 5, 0,
	/*                  ring 2 */  9,10,11,12,13,14,15,16,17, 6, 7, 8,
	/*                  ring 3 */ 23,24,25,26,27,28,29,30,31,32,33,34,35,18,19,20,21,22,
	/* board B (bottom) ring 1 */  1, 0, 5, 4, 3, 2,
	/*                  ring 2 */  9, 8, 7, 6,17,16,15,14,13,12,11,10,
	/*                  ring 3 */ 22,21,20,19,18,35,34,33,32,31,30,29,28,27,26,25,24,23,
};

void geom_build(vec3_t pos[PE_NUM_CHANNELS])
{
	for (int ch = 0; ch < PE_NUM_CHANNELS; ch++) {
		vec3_t h = g_bowl_hole[s_hole_of[ch]];
		if (ch < PE_NUM_CHANNELS / 2) {    /* board A = top bowl: same part rotated 180 deg about Y */
			h.x = -h.x;
			h.z = -h.z;
		}
		pos[ch] = h;                       /* board B = bottom bowl: as modelled */
	}
}
