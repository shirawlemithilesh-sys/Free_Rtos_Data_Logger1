# STM32 FreeRTOS Multi-Sensor Data Logger

A real-time multi-sensor data acquisition and monitoring system developed using the **STM32L476RG microcontroller and FreeRTOS**. The system collects data from multiple sensors, processes readings through dedicated RTOS tasks, and displays the information through UART serial monitoring and a 16×2 I2C LCD.

## Project Overview

This project demonstrates the implementation of a real-time embedded data logger using STM32 and FreeRTOS. Multiple sensors are interfaced with the microcontroller using ADC, GPIO and I2C communication.

FreeRTOS manages concurrent sensor acquisition and monitoring tasks, while UART provides serial debugging and data monitoring. A 16×2 LCD provides a local display of live sensor readings.

## Features

- **Real-time task scheduling:** FreeRTOS-based multitasking for sensor monitoring.
- **Analog data acquisition:** LDR interfaced through the STM32 ADC.
- **Temperature and humidity monitoring:** DHT11 digital sensor.
- **Object detection:** IR sensor using GPIO digital input.
- **Sound event detection:** Digital sound sensor with falling-edge event counting.
- **UART communication:** Serial monitoring through USART2 at 115200 baud.
- **I2C communication:** LCD interfacing through a PCF8574 I2C backpack.
- **Live data visualization:** Sensor readings displayed on a 16×2 character LCD.

## Hardware Components

| Component | Purpose |
|---|---|
| STM32 NUCLEO-L476RG | Main microcontroller |
| LDR module / divider | Ambient light measurement |
| DHT11 | Temperature and humidity measurement |
| IR sensor | Object detection |
| Sound sensor module | Sound event detection |
| 16×2 LCD with PCF8574 backpack | Local data display |

## Pin Configuration

| Peripheral / Sensor | STM32 Pin | Interface |
|---|---|---|
| LDR | PA0 | ADC1 Channel 5 |
| DHT11 | PA1 | GPIO |
| USART2 TX | PA2 | UART |
| USART2 RX | PA3 | UART |
| Onboard LED | PA5 | GPIO |
| LCD SCL | PB8 | I2C1 |
| LCD SDA | PB9 | I2C1 |
| IR Sensor | PC0 | GPIO Input |
| Sound Sensor | PC1 | GPIO Input |

**LCD I2C Address:** `0x27` (7-bit address)

## Software and Development Tools

- STM32CubeIDE v2.19.0
- STM32CubeMX peripheral configuration
- Embedded C
- STM32 HAL Drivers
- FreeRTOS (CMSIS-RTOS2 interface)
- Tera Term for UART monitoring
- Git and GitHub for version control

## RTOS Implementation

FreeRTOS is used to manage concurrent operations within the data logger.

### Default Task – Sensor Data Logger

- Reads LDR ADC values and IR sensor status every 1 second.
- Calculates sound events detected during the previous second.
- Reads temperature and humidity from the DHT11 every 2 seconds.
- Updates the LCD with the latest available sensor readings.
- Transmits sensor information through UART.
- Toggles the onboard status LED.

### Sound Task – Event Detection

- Continuously monitors the digital output of the sound sensor.
- Detects falling-edge transitions.
- Maintains a shared event counter.
- Uses a 1 ms polling delay.

The shared sound event counter is declared `volatile` and accessed by the logger task for reporting.

## LCD Display

The 16×2 LCD is interfaced through an I2C PCF8574 backpack.

The display presents live sensor information, including:

- Temperature
- Humidity
- Sound events per second
- LDR ADC readings
- IR sensor status

The LCD is updated periodically by the sensor logger task.

## UART Monitoring

USART2 is configured for 115200 baud, 8 data bits, no parity and 1 stop bit.

Serial output includes:

- Raw LDR ADC readings
- Temperature and humidity values
- IR sensor digital output
- Sound events per second
- Total sound events detected

Tera Term is used to observe the serial output during testing and debugging.

## Project Structure

```text
STM32_FreeRTOS_Multi_Sensor_Data_Logger/
│
├── Core/
│   ├── Inc/
│   │   ├── adc.h
│   │   ├── dht11.h
│   │   ├── gpio.h
│   │   ├── i2c.h
│   │   ├── lcd.h
│   │   ├── ldr.h
│   │   ├── usart.h
│   │   └── FreeRTOSConfig.h
│   │
│   └── Src/
│       ├── adc.c
│       ├── dht11.c
│       ├── freertos.c
│       ├── gpio.c
│       ├── i2c.c
│       ├── lcd.c
│       ├── ldr.c
│       ├── main.c
│       └── usart.c
│
├── Drivers/
├── Middlewares/
├── .project
├── .cproject
├── .ioc
└── README.md
```

## How to Build and Run

1. Clone or download this repository.
2. Open STM32CubeIDE.
3. Import the existing STM32 project.
4. Connect the NUCLEO-L476RG board through USB.
5. Build the project.
6. Flash the firmware to the STM32 board.
7. Open Tera Term and select the board's ST-LINK Virtual COM Port.
8. Configure the terminal for 115200 baud, 8-N-1.
9. Observe sensor readings through UART and the LCD.

## Project Status

Core sensor acquisition, FreeRTOS task execution, UART monitoring and I2C LCD integration have been implemented and tested on hardware.

## Future Improvements

- Add data logging to external storage.
- Implement low-power operation.
- Improve sensor event handling using hardware interrupts.
- Add wireless data transmission for remote monitoring.

---

**Developed by Mithilesh Shirawle**  
Electronics and Telecommunication Engineering  
GitHub: [shirawlemithilesh-sys](https://github.com/shirawlemithilesh-sys)
