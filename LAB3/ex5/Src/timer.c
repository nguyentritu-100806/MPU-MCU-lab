#include "main.h"
#include "timer.h"
#include "input_reading.h"

static volatile uint16_t timer_counter[MAX_TIMER];
volatile uint8_t timer_flag[MAX_TIMER];

// Ex4: duration is in ms, convert to tick by TIMER_CYCLE
void setTimer(uint8_t index, uint16_t duration_ms) {
    if (index >= MAX_TIMER)
    	return;
    uint16_t ticks = duration_ms / TIMER_CYCLE;
    if (ticks == 0)
    	ticks = 1;
    timer_counter[index] = ticks;
    timer_flag[index] = 0;
}

void timerRun(void) {
    for (uint8_t i = 0; i < MAX_TIMER; i++) {
        if (timer_counter[i] > 0) {
            timer_counter[i]--;
            if (timer_counter[i] == 0)
            	timer_flag[i] = 1;
        }
    }
}

//Ex3/Ex5: TIM2 interrupt every TIMER_CYCLE ms
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        button_reading();   //Ex5: debounce 3 buttons
        timerRun();         //Ex4: software timers
    }
}
