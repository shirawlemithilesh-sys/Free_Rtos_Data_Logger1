/*
 * mpu6050.h
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */

#ifndef MPU6050_H
#define MPU6050_H

#include "stdint.h"
#include "stm32l4xx_hal.h"

HAL_StatusTypeDef MPU6050_ReadWhoAmI(uint8_t *id);

#endif
