#ifndef APP_JOYSTICK_H_
#define APP_JOYSTICK_H_

#include <stdbool.h>
#include <stdint.h>

void joy_init(void);            /* before the scheduler: starts the ADC + DMA */
void joy_task(void *arg);       /* 50 Hz */
bool joy_enable(bool on);       /* ON refused if the stick isn't centred / ADC not running */
bool joy_is_enabled(void);
void joy_read(uint16_t *x, uint16_t *y, bool *up, bool *down);   /* raw values, for testing */

#endif /* APP_JOYSTICK_H_ */
