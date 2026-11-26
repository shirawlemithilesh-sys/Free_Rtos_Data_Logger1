/*
 * ldr.c
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */



#include "ldr.h"
#include "adc.h"

HAL_StatusTypeDef LDR_Init(void)
{
    return HAL_ADCEx_Calibration_Start(&hadc1,
                                       ADC_SINGLE_ENDED);
}

HAL_StatusTypeDef LDR_ReadRaw(uint16_t *raw)
{
    HAL_StatusTypeDef status;

    if (raw == NULL)
    {
        return HAL_ERROR;
    }

    status = HAL_ADC_Start(&hadc1);

    if (status != HAL_OK)
    {
        return status;
    }

    status = HAL_ADC_PollForConversion(&hadc1, 10);

    if (status == HAL_OK)
    {
        *raw = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }

    HAL_ADC_Stop(&hadc1);

    return status;
}

float LDR_RawToVoltage(uint16_t raw)
{
    return ((float)raw * 3.3f) / 4095.0f;
}
