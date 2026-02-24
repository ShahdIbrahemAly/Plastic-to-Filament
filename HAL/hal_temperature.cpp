/**
 * @file    hal_temperature.cpp
 * @brief   HAL - DS18B20 Temperature Sensor Driver Implementation
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#include "hal_temperature.h"
#include "../MCAL/mcal_gpio.h"
#include <OneWire.h>
#include <DallasTemperature.h>

// ---------------------------------------------------------------------------
// Private objects
// ---------------------------------------------------------------------------

static OneWire          s_oneWire(PIN_ONE_WIRE_BUS);
static DallasTemperature s_sensors(&s_oneWire);

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void HAL_Temperature_Init(void)
{
    s_sensors.begin();
    Serial.println("[HAL_Temperature] DS18B20 sensor initialized.");
}

float HAL_Temperature_ReadCelsius(void)
{
    s_sensors.requestTemperatures();
    float tempC = s_sensors.getTempCByIndex(0);

    if (tempC == DEVICE_DISCONNECTED_C)
    {
        Serial.println("[HAL_Temperature] ERROR: Sensor disconnected or read failed!");
        return HAL_TEMP_READ_ERROR;
    }
    return tempC;
}
