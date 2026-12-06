#include "main.h"
#include "timer.h"
#include "led_display.h"

#define LED_ON  GPIO_PIN_SET
#define LED_OFF GPIO_PIN_RESET

//mã hiển thị từ 0->9 anode chung
static const uint8_t seg_code[10] = {
    0xC0, //0
	0xF9, //1
	0xA4, //2
	0xB0, //3
	0x99, //4
	0x92, //5
	0x82, //6
	0xF8, //7
	0x80, //8
	0x90  //9
};

static const uint16_t en_pin[4] = { Digit_1_Pin, Digit_2_Pin, Digit_3_Pin, Digit_4_Pin };
#define EN_PORT GPIOB //portB

static uint8_t led_buffer[4];
static uint8_t scan_index = 0;
static uint8_t blink_on = 0;

void display_init(void) {
    for (uint8_t i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(EN_PORT, en_pin[i], GPIO_PIN_SET);   //tích cực mức thấp
        led_buffer[i] = 0;
    }
    scan_index = 0;
    setTimer(TIM_SCAN, SCAN_PERIOD_MS);
}
//set led 1
void led_set_road1(LightColor c) {
    HAL_GPIO_WritePin(LED_RED1_GPIO_Port, LED_RED1_Pin, (c == COLOR_RED) ? LED_ON : LED_OFF);
    HAL_GPIO_WritePin(LED_YELLOW1_GPIO_Port, LED_YELLOW1_Pin, (c == COLOR_AMBER) ? LED_ON : LED_OFF);
    HAL_GPIO_WritePin(LED_GREEN1_GPIO_Port, LED_GREEN1_Pin, (c == COLOR_GREEN) ? LED_ON : LED_OFF);
}
//set led 2
void led_set_road2(LightColor c) {
    HAL_GPIO_WritePin(LED_RED2_GPIO_Port, LED_RED2_Pin, (c == COLOR_RED) ? LED_ON : LED_OFF);
    HAL_GPIO_WritePin(LED_YELLOW1A5_GPIO_Port, LED_YELLOW1A5_Pin, (c == COLOR_AMBER) ? LED_ON : LED_OFF);
    HAL_GPIO_WritePin(LED_GREEN1A6_GPIO_Port, LED_GREEN1A6_Pin, (c == COLOR_GREEN) ? LED_ON : LED_OFF);
}
//tắt hết các led
void led_all_off(void) {
    HAL_GPIO_WritePin(LED_RED1_GPIO_Port, LED_RED1_Pin, LED_OFF);
    HAL_GPIO_WritePin(LED_YELLOW1_GPIO_Port, LED_YELLOW1_Pin, LED_OFF);
    HAL_GPIO_WritePin(LED_GREEN1_GPIO_Port, LED_GREEN1_Pin, LED_OFF);
    HAL_GPIO_WritePin(LED_RED2_GPIO_Port, LED_RED2_Pin, LED_OFF);
    HAL_GPIO_WritePin(LED_YELLOW1A5_GPIO_Port, LED_YELLOW1A5_Pin, LED_OFF);
    HAL_GPIO_WritePin(LED_GREEN1A6_GPIO_Port, LED_GREEN1A6_Pin, LED_OFF);
}
//tắt blink
void led_blink_reset(void) {
	blink_on = 0;
}

void led_blink(LightColor c) {
    if (timer_flag[TIM_BLINK]) {
        setTimer(TIM_BLINK, BLINK_HALF_PERIOD_MS);
        blink_on = !blink_on;
        led_all_off();
        if (blink_on) {
            led_set_road1(c);
            led_set_road2(c);
        }
    }
}

void display_normal(uint8_t road1, uint8_t road2) {
    led_buffer[0] = road1 / 10; //hàng chục
    led_buffer[1] = road1 % 10;	//hàng đơn vị
    led_buffer[2] = road2 / 10;	//hàng chục
    led_buffer[3] = road2 % 10;	//hàng đơn vị
}

void display_mode(uint8_t mode_no, uint8_t value) {
    led_buffer[0] = mode_no / 10; //led7 1 2 hiển thị mode, led7 3 4 hiển thị giá trị của led đang chỉnh
    led_buffer[1] = mode_no % 10;
    led_buffer[2] = value / 10;
    led_buffer[3] = value % 10;
}

void display_scan(void) {
    if (!timer_flag[TIM_SCAN])
    	return;
    setTimer(TIM_SCAN, SCAN_PERIOD_MS);

    // tắt cả 4 số trước khi đổi dữ liệu (chống bóng mờ)
    for (uint8_t i = 0; i < 4; i++)
        HAL_GPIO_WritePin(EN_PORT, en_pin[i], GPIO_PIN_SET);

    // xuất mã 7 đoạn ra PB0->PB6
    GPIOB->ODR = (GPIOB->ODR & 0xFF80) | (seg_code[led_buffer[scan_index]] & 0x7F);

    // bật led7 đoạn được scan hiện tại
    HAL_GPIO_WritePin(EN_PORT, en_pin[scan_index], GPIO_PIN_RESET);
    scan_index = (scan_index + 1) % 4;
}
