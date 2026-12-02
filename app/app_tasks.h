#ifndef APP_APP_TASKS_H_
#define APP_APP_TASKS_H_

#include "FreeRTOS.h"
#include "task.h"

/* Higher number = more urgent. Idle = 0, FreeRTOS timer service = 2. */
#define PRIO_SAFETY   (tskIDLE_PRIORITY + 5)
#define PRIO_MOTION   (tskIDLE_PRIORITY + 4)
#define PRIO_COMMAND  (tskIDLE_PRIORITY + 3)
#define PRIO_JOY      (tskIDLE_PRIORITY + 3)
#define PRIO_REPORT   (tskIDLE_PRIORITY + 1)



void app_tasks_create(void);   /* call once, before the scheduler starts */
void app_fatal(void);          /* unrecoverable error: drivers off, wait for watchdog reset */

#define ALIVE_SAFETY   (1u << 0)
#define ALIVE_MOTION   (1u << 1)
#define ALIVE_COMMAND  (1u << 2)
#define ALIVE_JOY      (1u << 3)

#define ALIVE_ALL      (ALIVE_SAFETY | ALIVE_MOTION | ALIVE_COMMAND | ALIVE_JOY)

void app_checkin(uint32_t bit);   /* each task calls this at least every 500 ms */

#endif /* APP_APP_TASKS_H_ */
