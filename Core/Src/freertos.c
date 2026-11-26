/* USER CODE BEGIN Header */
/**
 * File Name          : freertos.c
 * Description        : FreeRTOS application code (multi sensor data logger)
 *                      LDR + DHT11 + IR + sound sensor -> UART2 and I2C LCD
 */
/* USER CODE END Header */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
#include "ldr.h"
#include "usart.h"
#include "dht11.h"
#include "sound_sensor.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* ---------------- Configuration ---------------- */

#define FAST_UPDATE_MS       1000U
#define DHT_UPDATE_MS        2000U

/* 1 = print an I2C bus scan on UART at boot (same messages as before) */
#define I2C_SCAN_ON_BOOT     1

/* 0 = polling task (no CubeMX change needed)
 * 1 = EXTI interrupt on PC1 (set PC1 to GPIO_EXTI1, falling edge,
 *     enable EXTI1 interrupt, NVIC priority >= 5 in CubeMX) */
#define USE_SOUND_EXTI       0

/* Polling mode: 0 = catch every pulse the 1 ms poll can see */
#define SOUND_DEBOUNCE_MS    0U

/* ---------------- Shared variables ---------------- */

volatile uint32_t sound_events = 0;   /* total falling edges (sound events) */

/* ---------------- Task attributes ---------------- */

osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
    .name = "defaultTask",
    .stack_size = 384 * 4,            /* snprintf for UART + LCD lines */
    .priority = (osPriority_t)osPriorityNormal,
};

#if !USE_SOUND_EXTI
osThreadId_t soundTaskHandle;
const osThreadAttr_t soundTask_attributes = {
    .name = "SoundTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t)osPriorityAboveNormal,  /* higher than logger */
};
#endif

/* ---------------- UART helpers ---------------- */

static void UART_PrintText(const char *text)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)text,
                      (uint16_t)strlen(text), HAL_MAX_DELAY);
}

static void UART_PrintLDR(uint16_t value)
{
    char message[] = "LDR Raw: 0000\r\n";

    message[9]  = '0' + (value / 1000) % 10;
    message[10] = '0' + (value / 100) % 10;
    message[11] = '0' + (value / 10) % 10;
    message[12] = '0' + value % 10;

    HAL_UART_Transmit(&huart2, (uint8_t *)message,
                      sizeof(message) - 1, HAL_MAX_DELAY);
}

static void UART_PrintDHT(DHT11_Data data)
{
    char message[50];

    int len = snprintf(message, sizeof(message),
                       "Temperature: %d C | Humidity: %d %%\r\n",
                       data.temperature, data.humidity);

    if (len > 0)
    {
        HAL_UART_Transmit(&huart2, (uint8_t *)message,
                          (uint16_t)len, HAL_MAX_DELAY);
    }
}

static void UART_PrintIR(GPIO_PinState state)
{
    char message[] = "IR OUT: 0\r\n";

    if (state == GPIO_PIN_SET)
    {
        message[8] = '1';
    }

    HAL_UART_Transmit(&huart2, (uint8_t *)message,
                      sizeof(message) - 1, HAL_MAX_DELAY);
}

/* Prints: events in the last second, plus total events */
static void UART_PrintSound(uint32_t events_per_sec, uint32_t total)
{
    char message[60];

    int len = snprintf(message, sizeof(message),
                       "SOUND EVENTS/s: %lu | TOTAL: %lu\r\n",
                       (unsigned long)events_per_sec,
                       (unsigned long)total);

    if (len > 0)
    {
        HAL_UART_Transmit(&huart2, (uint8_t *)message,
                          (uint16_t)len, HAL_MAX_DELAY);
    }
}

#if I2C_SCAN_ON_BOOT
/* Lists every device that answers on the LCD's I2C bus */
static void UART_ScanI2C(void)
{
    char msg[40];

    UART_PrintText("I2C Scanner Started\r\n");

    for (uint8_t a = 1; a < 127; a++)
    {
        if (HAL_I2C_IsDeviceReady(&LCD_I2C_HANDLE,
                                  (uint16_t)(a << 1), 1, 10) == HAL_OK)
        {
            snprintf(msg, sizeof(msg), "I2C Device Found: 0x%02X\r\n", a);
            UART_PrintText(msg);
        }
    }
}
#endif

/* ---------------- LCD helpers ---------------- */

/* Writes one full 16-char row (pads with spaces so old text is erased) */
static void LCD_ShowLine(uint8_t row, const char *text)
{
    char line[LCD_COLS + 1];

    snprintf(line, sizeof(line), "%-16s", text);
    LCD_SetCursor(row, 0);
    LCD_Print(line);
}

static void LCD_ShowReadings(bool dht_valid, int temp, int hum,
                             uint16_t ldr, GPIO_PinState ir,
                             uint32_t sound_per_sec)
{
    char buf[24];

    /* Row 0:  T:30C H:51% S:2 */
    if (dht_valid)
    {
        snprintf(buf, sizeof(buf), "T:%dC H:%d%% S:%lu",
                 temp, hum, (unsigned long)sound_per_sec);
    }
    else
    {
        snprintf(buf, sizeof(buf), "T:--C H:--%% S:%lu",
                 (unsigned long)sound_per_sec);
    }
    LCD_ShowLine(0, buf);

    /* Row 1:  LDR:0718 IR:0 */
    snprintf(buf, sizeof(buf), "LDR:%04u IR:%d",
             (unsigned)ldr, (ir == GPIO_PIN_SET) ? 1 : 0);
    LCD_ShowLine(1, buf);
}

/* ---------------- Prototypes ---------------- */

void StartDefaultTask(void *argument);
#if !USE_SOUND_EXTI
void SoundTask(void *argument);
#endif

/* ---------------- FreeRTOS init ---------------- */

void MX_FREERTOS_Init(void)
{
    defaultTaskHandle = osThreadNew(StartDefaultTask, NULL,
                                    &defaultTask_attributes);
    if (defaultTaskHandle == NULL)
    {
        Error_Handler();
    }

#if !USE_SOUND_EXTI
    soundTaskHandle = osThreadNew(SoundTask, NULL, &soundTask_attributes);
    if (soundTaskHandle == NULL)
    {
        Error_Handler();
    }
#endif
}

/* ---------------- Logger task ---------------- */

void StartDefaultTask(void *argument)
{
    uint16_t ldr_raw = 0;
    DHT11_Data dht_data;
    GPIO_PinState ir_state = GPIO_PIN_RESET;

    bool dht_valid = false;
    int  last_temp = 0;
    int  last_hum  = 0;

    uint32_t current_time;
    uint32_t last_fast_update;
    uint32_t last_dht_update;
    uint32_t last_events = 0;

#if I2C_SCAN_ON_BOOT
    UART_ScanI2C();
#endif

    /* ---- LCD first, so you get visual feedback immediately ---- */
    bool lcd_ok = (LCD_Init() == HAL_OK);

    if (lcd_ok)
    {
        char msg[40];
        snprintf(msg, sizeof(msg), "LCD found at 0x%02X\r\n", LCD_GetAddress());
        UART_PrintText(msg);

        LCD_ShowLine(0, "Data Logger");
        LCD_ShowLine(1, "Starting...");
    }
    else
    {
        UART_PrintText("LCD NOT FOUND on I2C bus (check wiring / I2C handle)\r\n");
    }

    DHT11_Init();

    if (LDR_Init() != HAL_OK)
    {
        Error_Handler();
    }

    osDelay(2000);   /* sensor stabilization */

    current_time     = osKernelGetTickCount();
    last_fast_update = current_time;
    last_dht_update  = current_time;
    last_events      = sound_events;

    for (;;)
    {
        current_time = osKernelGetTickCount();

        /* ---- LDR, IR, sound every 1000 ms ---- */
        if ((current_time - last_fast_update) >= FAST_UPDATE_MS)
        {
            last_fast_update += FAST_UPDATE_MS;   /* no drift */

            if (LDR_ReadRaw(&ldr_raw) == HAL_OK)
            {
                UART_PrintLDR(ldr_raw);
            }

            ir_state = HAL_GPIO_ReadPin(IR_SENSOR_OUT_GPIO_Port,
                                        IR_SENSOR_OUT_Pin);
            UART_PrintIR(ir_state);

            /* Snapshot the counter once (32-bit read is atomic on Cortex-M) */
            uint32_t now_events = sound_events;
            uint32_t per_sec    = now_events - last_events;
            UART_PrintSound(per_sec, now_events);
            last_events = now_events;

            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);   /* status LED */

            /* Live readings on the LCD */
            if (lcd_ok)
            {
                LCD_ShowReadings(dht_valid, last_temp, last_hum,
                                 ldr_raw, ir_state, per_sec);
            }
        }

        /* ---- DHT11 every 2000 ms ---- */
        if ((current_time - last_dht_update) >= DHT_UPDATE_MS)
        {
            last_dht_update += DHT_UPDATE_MS;

            /* Stop task switching during the timing-critical bit-bang read.
             * Interrupts stay enabled, so HAL tick / SysTick still work. */
            vTaskSuspendAll();
            DHT11_Status st = DHT11_Read(&dht_data);
            xTaskResumeAll();

            if (st == DHT11_OK)
            {
                dht_valid = true;
                last_temp = dht_data.temperature;
                last_hum  = dht_data.humidity;
                UART_PrintDHT(dht_data);
            }
            else
            {
                UART_PrintText("DHT11 Read Failed\r\n");
            }
        }

        osDelay(1);
    }
}

/* ---------------- Sound detection ---------------- */

#if USE_SOUND_EXTI

/* EXTI mode: runs in interrupt context, no FreeRTOS API used,
 * so it cannot miss short pulses and needs no task. */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_1)      /* PC1 */
    {
        sound_events++;
    }
}

#else

/* Polling mode: counts falling edges only (one per sound event). */
void SoundTask(void *argument)
{
    GPIO_PinState current_state;
    GPIO_PinState candidate_state;
    GPIO_PinState stable_state;
    uint32_t candidate_time;

    stable_state    = SOUND_SENSOR_Read();
    candidate_state = stable_state;
    candidate_time  = osKernelGetTickCount();

    for (;;)
    {
        current_state = SOUND_SENSOR_Read();

        if (current_state != candidate_state)
        {
            candidate_state = current_state;
            candidate_time  = osKernelGetTickCount();
        }

        if ((candidate_state != stable_state) &&
            ((osKernelGetTickCount() - candidate_time) >= SOUND_DEBOUNCE_MS))
        {
            stable_state = candidate_state;

            if (stable_state == GPIO_PIN_RESET)   /* falling edge = sound */
            {
                sound_events++;
            }
        }

        osDelay(1);
    }
}

#endif
