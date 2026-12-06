// Ex5 (mode button) + Ex7/Ex8/Ex9 (inc / set buttons)
#include "main.h"
#include "global.h"
#include "timer.h"
#include "input_reading.h"
#include "input_processing.h"
#include "led_display.h"
#include "traffic_fsm.h"

enum ButtonState { BUTTON_RELEASED, BUTTON_PRESSED, BUTTON_PRESSED_MORE_THAN_1_SECOND }; // định nghĩa 3 trạng thái của nút nhấn
static enum ButtonState buttonState[NO_OF_BUTTONS];   // 1 fsm mỗi button

static uint8_t current_value_of_mode(void) {
    switch (mode) {
        case MODE_RED:
        	return red_time;
        case MODE_AMBER:
        	return amber_time;
        case MODE_GREEN:
        	return green_time;
        default:
        	return 1;
    }
}

//đảm bảo ràng buộc đỏ=vàng +xanh
static void apply_constraint(LightColor changed) {
    if (changed == COLOR_RED) {
        if (red_time < 2)
        	red_time = 2; //chặn dưới phòng hờ
        if (amber_time >= red_time)	 //chặn trên đèn vàng
        	amber_time = red_time - 1;

        green_time = red_time - amber_time; //đổi đỏ thì tính lại green
    }
    else {                                   //đổi amber hoặc green
        if (amber_time > 98)
        	amber_time = 98;
        if (amber_time + green_time > 99)
        	green_time = 99 - amber_time;
        red_time = amber_time + green_time; //đổi xanh hoặc vàng thì tính lại đỏ
    }
}

// Ex5/Ex6: khi đổi mode
static void enter_mode(void) {
    led_all_off();
    led_blink_reset();
    if (mode == MODE_NORMAL) {
        traffic_init();                         // Ex10: restart normal cycle
    }
    else { //mode  2 3 4
    	//lấy giá trị hiện tại
        temp_value = current_value_of_mode();   // Ex7-9:
        setTimer(TIM_BLINK, BLINK_HALF_PERIOD_MS);
    }
}

// Ex7/Ex8/Ex9: second button
static void increase_value(void) {
    if (mode == MODE_NORMAL)
    	return;
    temp_value++;
    if (temp_value > 99) //vượt quá 99 thì reset về 1
    	temp_value = 1;
}

// Ex7/Ex8/Ex9: third button
static void set_value(void) {
    switch (mode) {
        case MODE_RED:                          // Ex7
            red_time = temp_value;
            apply_constraint(COLOR_RED);
            break;
        case MODE_AMBER:                        // Ex8
            amber_time = temp_value;
            apply_constraint(COLOR_AMBER);
            break;
        case MODE_GREEN:                        // Ex9
            green_time = temp_value;
            apply_constraint(COLOR_GREEN);
            break;
        default:
            return;
    }
    temp_value = current_value_of_mode();       //lấy giá trị hiện tại trước khi cộng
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
        case BTN_INC:  //Ex7/8/9
        	increase_value();
        	break;
        case BTN_SET:  //Ex7/8/9
        	set_value();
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
                if (i == BTN_INC)
                	setTimer(TIM_AUTO_INC, 500);
            }
            break;
        case BUTTON_PRESSED_MORE_THAN_1_SECOND:
            if (!is_button_pressed(i)) {
                buttonState[i] = BUTTON_RELEASED;
            }
            else if (i == BTN_INC && timer_flag[TIM_AUTO_INC]) {
                setTimer(TIM_AUTO_INC, 500);    //tự tăng mỗi nữa giây khi nhấn nút 2
                increase_value();
            }
            break;
    }
}

void fsm_for_input_processing(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++)
    	button_fsm(i);
}
