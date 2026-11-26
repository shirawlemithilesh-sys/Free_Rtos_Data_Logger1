/*
 * sound_sensor.c
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */

#include "sound_sensor.h"
#include "main.h"

GPIO_PinState SOUND_SENSOR_Read(void)
{
    return HAL_GPIO_ReadPin(SOUND_SENSOR_OUT_GPIO_Port,
                            SOUND_SENSOR_OUT_Pin);
}
