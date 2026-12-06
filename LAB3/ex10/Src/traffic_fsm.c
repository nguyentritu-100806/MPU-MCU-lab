// Ex10: traffic light (Mode 1) + output of modify modes
#include "main.h"
#include "global.h"
#include "timer.h"
#include "led_display.h"
#include "traffic_fsm.h"

static LightColor state1, state2;    //	current colour của road 1 / road 2
static uint8_t    count1, count2;    // số giây còn lại của màu đó

// one second passes for one road
static void step(LightColor *s, uint8_t *c) {
    if (*c > 0)
    	(*c)--; //giảm một dây
    if (*c == 0) {
        switch (*s) { //chạy hết time màu này thì qua màu khác ngay
            case COLOR_GREEN:
            	*s = COLOR_AMBER;
            	*c = amber_time;
            	break;
            case COLOR_AMBER:
            	*s = COLOR_RED;
            	*c = red_time;
            	break;
            case COLOR_RED:
            	*s = COLOR_GREEN;
            	*c = green_time;
            	break;
        }
    }
}

//mode 1 start: road 1 GREEN, road 2 RED
void traffic_init(void) {
    state1 = COLOR_GREEN;
    count1 = green_time;
    state2 = COLOR_RED;
    count2 = red_time;
    led_set_road1(state1);
    led_set_road2(state2);
    display_normal(count1, count2);
    setTimer(TIM_ONE_SECOND, 1000);
}

void fsm_for_traffic(void) {
    if (mode == MODE_NORMAL) {                      // Ex10: Mode 1
        if (timer_flag[TIM_ONE_SECOND]) {
            setTimer(TIM_ONE_SECOND, 1000);
            step(&state1, &count1);
            step(&state2, &count2);
            led_set_road1(state1);
            led_set_road2(state2);
            display_normal(count1, count2);
        }
    }
    else {                                        // Ex6/7/8/9: Mode 2,3,4
        display_mode(mode, temp_value);             // mode + value on 7-seg
        led_blink((LightColor)(mode - MODE_RED));   // red / amber / green 2Hz
    }
}
