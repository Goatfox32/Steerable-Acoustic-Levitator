/*
 * phase_engine.h
 *
 *  Created on: Nov 29, 2026
 *      Author: Jacob Edwards & Braden Vanderwoerd
 */

#ifndef APP_PHASE_ENGINE_H_
#define APP_PHASE_ENGINE_H_

#include <stdint.h>

#define PE_NUM_CHANNELS  72    /* 0-35 = board A IN1-36, 36-71 = board B IN1-36 */
#define PE_NUM_PORTS      6    /* GPIO ports E, F, D, G, C, B - one DMA stream each */
#define PE_STEPS         16    /* phase steps per 40 kHz cycle, 22.5 degrees each */
#define PE_OFF         0xFF    /* special phase value: keep this channel low */

void pe_init(void);   /* channel pins -> outputs, all low; silence pattern loaded */

int  pe_set_phases(const uint8_t phase[PE_NUM_CHANNELS]);  /* 0 = ok, -1 = bad value, nothing changed */

int  pe_start(void);   /* arm DMA + start TIM1/TIM8. 0 = ok, -1 = failed (outputs stay low) */

#endif /* APP_PHASE_ENGINE_H_ */
