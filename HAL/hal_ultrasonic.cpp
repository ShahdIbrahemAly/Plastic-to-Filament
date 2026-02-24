/**
 * @file    hal_ultrasonic.cpp
 * @brief   HAL - Ultrasonic Sensor Driver Implementation
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#include "hal_ultrasonic.h"
#include "../MCAL/mcal_gpio.h"
#include <NewPing.h>

// ---------------------------------------------------------------------------
// Private sensor array
// ---------------------------------------------------------------------------

static NewPing* s_sensors[HAL_ULTRASONIC_COUNT] = {nullptr};

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void HAL_Ultrasonic_Init(void)
{
    // Instantiate sensors — stored as pointers so NewPing can be created here
    static NewPing sensor1(PIN_ULTRASONIC_1_TRIG, PIN_ULTRASONIC_1_ECHO, HAL_ULTRASONIC_MAX_DIST_CM);
    static NewPing sensor2(PIN_ULTRASONIC_2_TRIG, PIN_ULTRASONIC_2_ECHO, HAL_ULTRASONIC_MAX_DIST_CM);
    static NewPing sensor3(PIN_ULTRASONIC_3_TRIG, PIN_ULTRASONIC_3_ECHO, HAL_ULTRASONIC_MAX_DIST_CM);
    static NewPing sensor4(PIN_ULTRASONIC_4_TRIG, PIN_ULTRASONIC_4_ECHO, HAL_ULTRASONIC_MAX_DIST_CM);

    s_sensors[HAL_ULTRASONIC_TANK1_RAW]    = &sensor1;
    s_sensors[HAL_ULTRASONIC_SHREDDER_OUT] = &sensor2;
    s_sensors[HAL_ULTRASONIC_TANK2_PELLET] = &sensor3;
    s_sensors[HAL_ULTRASONIC_EXTRUDER_IN]  = &sensor4;

    Serial.println("[HAL_Ultrasonic] 4 ultrasonic sensors initialized.");
}

float HAL_Ultrasonic_ReadDistance(HAL_UltrasonicSensor_t sensor)
{
    if (sensor >= HAL_ULTRASONIC_COUNT || s_sensors[sensor] == nullptr)
    {
        Serial.println("[HAL_Ultrasonic] ERROR: Invalid sensor index.");
        return HAL_ULTRASONIC_OUT_OF_RANGE;
    }

    delay(50); // Brief inter-ping delay to prevent acoustic interference
    unsigned int distanceCm = s_sensors[sensor]->ping_cm();

    if (distanceCm == 0)
    {
        // NewPing returns 0 when no echo is received within max range
        return HAL_ULTRASONIC_OUT_OF_RANGE;
    }
    return (float)distanceCm;
}

bool HAL_Ultrasonic_IsMaterialPresent(float distance)
{
    return (distance <= HAL_ULTRASONIC_MATERIAL_THRESHOLD_CM);
}

String HAL_Ultrasonic_GetTankStatus(float distance)
{
    return HAL_Ultrasonic_IsMaterialPresent(distance) ? "full" : "empty";
}
