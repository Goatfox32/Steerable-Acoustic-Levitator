#ifndef APP_SYSTEM_H_
#define APP_SYSTEM_H_

#include <stdbool.h>

typedef enum { SYS_BOOT, SYS_IDLE, SYS_HOLDING, SYS_MOVING, SYS_FAULT } sys_state_t;
typedef enum { FAULT_NONE, FAULT_ESTOP, FAULT_ENGINE, FAULT_LINK, FAULT_TASK } fault_t;

void        sys_boot_result(bool engine_ok);  /* main(), BEFORE the scheduler starts */
bool        sys_arm(void);                    /* IDLE -> HOLDING, drivers on. false if refused */
void        sys_disarm(void);                 /* HOLDING/MOVING -> IDLE, drivers off */
void        sys_fault(fault_t why);           /* any -> FAULT, drivers off (task context) */
bool        sys_reset(void);                  /* FAULT -> IDLE, only if e-stop released */
void        sys_estop_isr(void);              /* e-stop ISR only: drivers off + latch */

sys_state_t sys_get_state(void);
fault_t     sys_get_fault(void);
const char *sys_state_name(sys_state_t s);
void        sys_set_moving(bool moving);      /* MotionTask only: HOLDING <-> MOVING */

#endif /* APP_SYSTEM_H_ */
