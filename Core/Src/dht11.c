/*
 * dht11.c
 *
 *  Created on: Nov 26, 2026
 *      Author: HP
 */



#include "dht11.h"
#include "main.h"

/* DWT microsecond timing */

static void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0;

    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void Delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = (SystemCoreClock / 1000000U) * us;

    while ((DWT->CYCCNT - start) < cycles)
    {
    }
}

/* Configure PA1 as input */

static void DHT11_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_DATA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(DHT11_DATA_GPIO_Port, &GPIO_InitStruct);
}

/* Configure PA1 as open-drain output */

static void DHT11_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_DATA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(DHT11_DATA_GPIO_Port, &GPIO_InitStruct);
}

/* Wait for the data pin to reach a required state */

static uint8_t DHT11_WaitForState(GPIO_PinState state,
                                  uint32_t timeout_us)
{
    uint32_t start = DWT->CYCCNT;

    uint32_t timeout_cycles =
        (SystemCoreClock / 1000000U) * timeout_us;

    while (HAL_GPIO_ReadPin(DHT11_DATA_GPIO_Port,
                            DHT11_DATA_Pin) != state)
    {
        if ((DWT->CYCCNT - start) > timeout_cycles)
        {
            return 0;
        }
    }

    return 1;
}

/* Initialize DHT11 */

void DHT11_Init(void)
{
    DWT_Init();

    DHT11_SetOutput();

    HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                      DHT11_DATA_Pin,
                      GPIO_PIN_SET);
}

/* Read DHT11 */

DHT11_Status DHT11_Read(DHT11_Data *data)
{
    uint8_t bytes[5] = {0};

    uint32_t primask;

    if (data == NULL)
    {
        return DHT11_ERROR;
    }

    /* Send start signal */

    DHT11_SetOutput();

    HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                      DHT11_DATA_Pin,
                      GPIO_PIN_RESET);

    HAL_Delay(20);

    /* Release data line */

    HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                      DHT11_DATA_Pin,
                      GPIO_PIN_SET);

    Delay_us(30);

    DHT11_SetInput();

    /*
     * Temporarily mask interrupts during the timing-sensitive
     * response and 40-bit data frame.
     */

    primask = __get_PRIMASK();
    __disable_irq();

    /* Sensor response: LOW -> HIGH -> LOW */

    if (!DHT11_WaitForState(GPIO_PIN_RESET, 120) ||
        !DHT11_WaitForState(GPIO_PIN_SET, 120) ||
        !DHT11_WaitForState(GPIO_PIN_RESET, 120))
    {
        if (primask == 0U)
        {
            __enable_irq();
        }

        DHT11_SetOutput();
        HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                          DHT11_DATA_Pin,
                          GPIO_PIN_SET);

        return DHT11_TIMEOUT;
    }

    /* Read 40 data bits */

    for (uint8_t i = 0; i < 40; i++)
    {
        uint8_t byte_index = i / 8U;

        /* Wait for the end of the 50us LOW pulse */

        if (!DHT11_WaitForState(GPIO_PIN_SET, 100))
        {
            if (primask == 0U)
            {
                __enable_irq();
            }

            DHT11_SetOutput();
            HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                              DHT11_DATA_Pin,
                              GPIO_PIN_SET);

            return DHT11_TIMEOUT;
        }

        /* Measure the HIGH pulse */

        uint32_t start = DWT->CYCCNT;

        if (!DHT11_WaitForState(GPIO_PIN_RESET, 100))
        {
            if (primask == 0U)
            {
                __enable_irq();
            }

            DHT11_SetOutput();
            HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                              DHT11_DATA_Pin,
                              GPIO_PIN_SET);

            return DHT11_TIMEOUT;
        }

        uint32_t pulse_cycles = DWT->CYCCNT - start;

        uint32_t pulse_us =
            pulse_cycles / (SystemCoreClock / 1000000U);

        /* HIGH pulse > 40us represents bit 1 */

        bytes[byte_index] <<= 1;

        if (pulse_us > 40U)
        {
            bytes[byte_index] |= 1U;
        }
    }

    if (primask == 0U)
    {
        __enable_irq();
    }

    /* Release data line */

    DHT11_SetOutput();

    HAL_GPIO_WritePin(DHT11_DATA_GPIO_Port,
                      DHT11_DATA_Pin,
                      GPIO_PIN_SET);

    /* Verify checksum */

    if ((uint8_t)(bytes[0] + bytes[1] +
                  bytes[2] + bytes[3]) != bytes[4])
    {
        return DHT11_CHECKSUM_ERROR;
    }

    /* Store sensor readings */

    data->humidity = bytes[0];
    data->temperature = bytes[2];

    return DHT11_OK;
}
