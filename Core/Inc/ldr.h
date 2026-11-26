/*
 * ldr.h
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */


#ifndef LDR_H
#define LDR_H

#include "stdint.h"
#include "stm32l4xx_hal.h"

HAL_StatusTypeDef LDR_Init(void);

HAL_StatusTypeDef LDR_ReadRaw(uint16_t *raw);

float LDR_RawToVoltage(uint16_t raw);

#endif
