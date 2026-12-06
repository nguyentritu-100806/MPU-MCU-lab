#ifndef INC_TIMER_H_
#define INC_TIMER_H_

#include <stdint.h>

#define TIMER_CYCLE 10          //ms between two TIM2 interrupts

#define MAX_TIMER      4
#define TIM_ONE_SECOND 0        //Ex10: 1 s tick of traffic light
#define TIM_BLINK      1        //Ex6 : 2 Hz blinking
#define TIM_SCAN       2        //Ex6 : 7-segment scanning
#define TIM_AUTO_INC   3        //Ex7-9: auto increase when hold > 1 s

extern volatile uint8_t timer_flag[MAX_TIMER];

void setTimer(uint8_t index, uint16_t duration_ms);
void timerRun(void);            //called every TIMER_CYCLE ms */

#endif /* INC_TIMER_H_ */
