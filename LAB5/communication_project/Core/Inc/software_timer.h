#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

extern uint8_t timer_flag;

void setTimer(uint32_t duration_ms);
void timerRun(void);
void stopTimer(void);

#endif