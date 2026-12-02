#ifndef APP_DEBUG_H_
#define APP_DEBUG_H_

#include <stdint.h>
#include "main.h"      /* DBG_Pin, DBG_GPIO_Port, and CMSIS (DWT, CoreDebug) */

void dbg_init(void);   /* start the cycle counter, unbuffer stdout */

/* CPU clock cycles since dbg_init() (216 per microsecond, wraps every ~19.9 s) */
static inline uint32_t dbg_cycles(void) { return DWT->CYCCNT; }

/* DBG pin (PA3) high/low in one store each - fast enough to time code with */
#define DBG_HIGH()  (DBG_GPIO_Port->BSRR = DBG_Pin)
#define DBG_LOW()   (DBG_GPIO_Port->BSRR = (uint32_t)DBG_Pin << 16)


#endif /* APP_DEBUG_H_ */
