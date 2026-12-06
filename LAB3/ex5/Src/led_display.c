#include "main.h"
#include "led_display.h"

#define LED_ON  GPIO_PIN_SET
#define LED_OFF GPIO_PIN_RESET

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
