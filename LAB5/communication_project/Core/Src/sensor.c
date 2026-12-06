#include "sensor.h"

extern ADC_HandleTypeDef hadc1;

void sensor_init(void)
{
    HAL_ADCEx_Calibration_Start(&hadc1);
}

uint32_t sensor_read(void)
{
    uint32_t value = 0;
    HAL_ADC_Start(&hadc1);

    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
        value = HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);

    return value;
}