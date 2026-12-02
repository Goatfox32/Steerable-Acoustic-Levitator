#ifndef APP_GEOMETRY_H_
#define APP_GEOMETRY_H_

#include "trap.h"            /* vec3_t, PE_NUM_CHANNELS */

#define GEOM_HOLES 36

/* Bottom-bowl face centres (mm), trap centre at origin. */
extern const vec3_t g_bowl_hole[GEOM_HOLES];

/* Face centre of every driver channel, both bowls */
void geom_build(vec3_t pos[PE_NUM_CHANNELS]);

#endif /* APP_GEOMETRY_H_ */
