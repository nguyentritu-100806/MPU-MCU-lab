#include "software_timer.h"
#include "main.h"

static uint32_t start_time = 0;
static uint32_t timer_duration = 0;
static uint8_t timer_active = 0;

uint8_t timer_flag = 0;

void setTimer(uint32_t duration_ms)
{
    start_time = HAL_GetTick();
    timer_duration = duration_ms;
    timer_flag = 0;
    timer_active = 1;
}

void timerRun(void)
{
    if (timer_active == 1)
    {
        if (HAL_GetTick() - start_time >= timer_duration)
        {
            timer_flag = 1;
            timer_active = 0;
        }
    }
}

void stopTimer(void)
{
    timer_active = 0;
    timer_flag = 0;
}