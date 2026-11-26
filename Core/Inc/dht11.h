/*
 * dht11.h
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */


#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>

typedef struct
{
    uint8_t humidity;
    uint8_t temperature;
} DHT11_Data;

typedef enum
{
    DHT11_OK = 0,
    DHT11_ERROR,
    DHT11_TIMEOUT,
    DHT11_CHECKSUM_ERROR
} DHT11_Status;

void DHT11_Init(void);

DHT11_Status DHT11_Read(DHT11_Data *data);

#endif
