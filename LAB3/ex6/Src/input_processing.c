// Ex5 (mode button) + Ex6 (hiển thị / nháy theo mode)
#include "main.h"
#include "global.h"
#include "timer.h"
#include "input_reading.h"
#include "input_processing.h"
#include "led_display.h"

enum ButtonState { BUTTON_RELEASED, BUTTON_PRESSED, BUTTON_PRESSED_MORE_THAN_1_SECOND }; // định nghĩa 3 trạng thái của nút nhấn
static enum ButtonState buttonState[NO_OF_BUTTONS];   // 1 fsm mỗi button

// Ex5/Ex6: khi đổi mode
static void enter_mode(void) {
    led_all_off();
    led_blink_reset();
    if (mode != MODE_NORMAL) {   //mode  2 3 4
        setTimer(TIM_BLINK, BLINK_HALF_PERIOD_MS);
    }
}

//1 sự kiện nhấn
static void on_button_press(uint8_t i) {
    switch (i) {
        case BTN_MODE:                          // Ex5: 1 -> 2 -> 3 -> 4 -> 1
            mode++;
            if (mode > MODE_GREEN)
            	mode = MODE_NORMAL;
            enter_mode();
            break;
    }
}

// fsm cho một button
static void button_fsm(uint8_t i) {
    switch (buttonState[i]) {
        case BUTTON_RELEASED:
            if (is_button_pressed(i)) {
                buttonState[i] = BUTTON_PRESSED;
                on_button_press(i);
            }
            break;
        case BUTTON_PRESSED:
            if (!is_button_pressed(i)) {
                buttonState[i] = BUTTON_RELEASED;
            }
            else if (is_button_pressed_1s(i)) {
                buttonState[i] = BUTTON_PRESSED_MORE_THAN_1_SECOND;
            }
            break;
        case BUTTON_PRESSED_MORE_THAN_1_SECOND:
            if (!is_button_pressed(i)) {
                buttonState[i] = BUTTON_RELEASED;
            }
            break;
    }
}

void fsm_for_input_processing(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++)
    	button_fsm(i);
}
