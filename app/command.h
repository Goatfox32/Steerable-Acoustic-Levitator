#ifndef APP_COMMAND_H_
#define APP_COMMAND_H_

void command_init(void);           /* before the scheduler */
void command_task(void *arg);

#endif /* APP_COMMAND_H_ */
