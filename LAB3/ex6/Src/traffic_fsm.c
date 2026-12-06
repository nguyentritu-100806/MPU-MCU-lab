// Ex6: hiển thị mode + nháy LED (Mode 2,3,4)
#include "main.h"
#include "global.h"
#include "timer.h"
#include "led_display.h"
#include "traffic_fsm.h"

void fsm_for_traffic(void) {
    if (mode != MODE_NORMAL) {                      // Ex6/7/8/9: Mode 2,3,4
        display_mode(mode, temp_value);             // mode + value on 7-seg
        led_blink((LightColor)(mode - MODE_RED));   // red / amber / green 2Hz
    }
}
