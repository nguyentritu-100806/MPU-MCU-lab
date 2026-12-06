#include "led.h"
#include "main.h"

static uint32_t last_toggle = 0;

void led_init(void)
{
    last_toggle = HAL_GetTick();

    HAL_GPIO_WritePin(
        LED_GPIO_Port,
        LED_Pin,
        GPIO_PIN_RESET
    );
}

void led_run(void)
{
    uint32_t current_time = HAL_GetTick();

    if (current_time - last_toggle >= LED_PERIOD_MS)
    {
        last_toggle = current_time;

        HAL_GPIO_TogglePin(
            LED_GPIO_Port,
            LED_Pin
        );
    }
}