#include "main.h"
#include "global.h"
#include "timer.h"
#include "input_reading.h"

#define BUTTON_IS_PRESSED  GPIO_PIN_RESET   //nhấn = 0
#define BUTTON_IS_RELEASED GPIO_PIN_SET		//thả = 1 do pull up
#define DURATION_FOR_AUTO_INCREASING (1000 / TIMER_CYCLE) //thời gian nhấn giữ để tự tăng


static GPIO_TypeDef * const buttonPort[NO_OF_BUTTONS] = { BTN_1_GPIO_Port, BTN_2_GPIO_Port, BTN_3_GPIO_Port };
static const uint16_t buttonPin[NO_OF_BUTTONS] = { BTN_1_Pin, BTN_2_Pin, BTN_3_Pin };

static GPIO_PinState buttonBuffer[NO_OF_BUTTONS];			//trạng thái nút đã lọc (kết quả cuối cùng)
static GPIO_PinState debounceButtonBuffer1[NO_OF_BUTTONS];  //lần đọc hiện tại
static GPIO_PinState debounceButtonBuffer2[NO_OF_BUTTONS];	//lần đọc trước đó
static uint8_t  flagForButtonPress1s[NO_OF_BUTTONS];		//cờ bật khi đã giữ đủ 1 giây
static uint16_t counterForButtonPress1s[NO_OF_BUTTONS];		//đếm số lần ngắt của nút liên tục được nhấn

//khởi tạo thì thả nút, reset flag và counter về 0
void button_init(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        buttonBuffer[i] = BUTTON_IS_RELEASED;
        debounceButtonBuffer1[i] = BUTTON_IS_RELEASED;
        debounceButtonBuffer2[i] = BUTTON_IS_RELEASED;
        flagForButtonPress1s[i] = 0;
        counterForButtonPress1s[i] = 0;
    }
}
//đọc mỗi 10ms
void button_reading(void) {
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        debounceButtonBuffer2[i] = debounceButtonBuffer1[i];	//lần trước
        debounceButtonBuffer1[i] = HAL_GPIO_ReadPin(buttonPort[i], buttonPin[i]);//hiện tại
        if (debounceButtonBuffer1[i] == debounceButtonBuffer2[i])
            buttonBuffer[i] = debounceButtonBuffer1[i];

        if (buttonBuffer[i] == BUTTON_IS_PRESSED) {
            if (counterForButtonPress1s[i] < DURATION_FOR_AUTO_INCREASING) {
                counterForButtonPress1s[i]++;
            }
            else { //đủ 1 giây
                flagForButtonPress1s[i] = 1;
            }
        }
        else {
            counterForButtonPress1s[i] = 0;
            flagForButtonPress1s[i] = 0;
        }
    }
}

unsigned char is_button_pressed(unsigned char index) {
    if (index >= NO_OF_BUTTONS)
    	return 0;
    return (buttonBuffer[index] == BUTTON_IS_PRESSED);
}

unsigned char is_button_pressed_1s(unsigned char index) {
    if (index >= NO_OF_BUTTONS)
    	return 0;
    return (flagForButtonPress1s[index] == 1);
}
