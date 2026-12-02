/*
 * pinmap.h
 *
 *  Created on: Nov 30, 2026
 *      Author: Jacob Edwards & Braden Vanderwoerd
 */

#ifndef APP_PINMAP_H_
#define APP_PINMAP_H_

#include <stdint.h>
#include "phase_engine.h"

/* Port index order MUST match the DMA stream order in phase_engine.c */
enum { PORT_E, PORT_F, PORT_D, PORT_G, PORT_C, PORT_B };

typedef struct {
    uint8_t board;   /* 0 = board A, 1 = board B */
    uint8_t input;   /* 1-36: L293D input number = ribbon wire number */
    uint8_t port;    /* PORT_E ... PORT_B */
    uint8_t bit;     /* pin number within the port, 0-15 */
} channel_t;

extern const channel_t g_channels[PE_NUM_CHANNELS];

#endif /* APP_PINMAP_H_ */
