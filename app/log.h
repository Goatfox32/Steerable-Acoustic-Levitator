#ifndef APP_LOG_H_
#define APP_LOG_H_

void log_init(void);                     /* before the scheduler */
void log_printf(const char *fmt, ...);   /* tasks only: blocks (sleeps) until sent */

#endif /* APP_LOG_H_ */
