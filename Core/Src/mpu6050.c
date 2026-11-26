/*
 * mpu6050.c
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */


#include "mpu6050.h"
#include "i2c.h"

#define MPU6050_ADDRESS       (0x68 << 1)
#define MPU6050_WHO_AM_I      0x75

HAL_StatusTypeDef MPU6050_ReadWhoAmI(uint8_t *id)
{
    if (id == NULL)
    {
        return HAL_ERROR;
    }

    return HAL_I2C_Mem_Read(&hi2c1,
                            MPU6050_ADDRESS,
                            MPU6050_WHO_AM_I,
                            I2C_MEMADD_SIZE_8BIT,
                            id,
                            1,
                            100);
}
