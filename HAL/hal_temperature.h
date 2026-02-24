/**
 * @file    hal_temperature.h
 * @brief   HAL - DS18B20 Temperature Sensor Driver
 * @details Provides initialization and reading functions for the DS18B20
 *          1-Wire temperature sensor connected to PIN_ONE_WIRE_BUS.
 *          Returns a sentinel value of -999.0f on read error.
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#ifndef HAL_TEMPERATURE_H
#define HAL_TEMPERATURE_H

#include <Arduino.h>

/// Sentinel value returned when the temperature sensor read fails
#define HAL_TEMP_READ_ERROR  -999.0f

/**
 * @brief  Initialize the DS18B20 sensor bus.
 * @note   Must be called once in setup() after MCAL initialization.
 */
void HAL_Temperature_Init(void);

/**
 * @brief  Read the current temperature from the first sensor on the bus.
 * @return Temperature in °C, or HAL_TEMP_READ_ERROR if sensor is disconnected.
 */
float HAL_Temperature_ReadCelsius(void);

#endif // HAL_TEMPERATURE_H
