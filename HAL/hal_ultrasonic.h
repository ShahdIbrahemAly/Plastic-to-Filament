/**
 * @file    hal_ultrasonic.h
 * @brief   HAL - Ultrasonic (HC-SR04 / NewPing) Sensor Driver
 * @details Manages four ultrasonic sensors used to detect material presence
 *          in tanks and at the shredder/extruder positions.
 *
 *          Sensor mapping:
 *            - Sensor 1 : Tank 1 - Raw Plastic
 *            - Sensor 2 : Shredder Output
 *            - Sensor 3 : Tank 2 - Plastic Pellets
 *            - Sensor 4 : Extruder Inlet
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#ifndef HAL_ULTRASONIC_H
#define HAL_ULTRASONIC_H

#include <Arduino.h>

/// Maximum sensing distance (cm) passed to NewPing
#define HAL_ULTRASONIC_MAX_DIST_CM  200

/// Distance (cm) below which material is considered present — calibrate per installation
#define HAL_ULTRASONIC_MATERIAL_THRESHOLD_CM  10.0f

/// Sentinel returned when no echo is detected within the max distance
#define HAL_ULTRASONIC_OUT_OF_RANGE  999.0f

// ---------------------------------------------------------------------------
// Sensor index enum for clarity
// ---------------------------------------------------------------------------
typedef enum {
    HAL_ULTRASONIC_TANK1_RAW    = 0,   ///< Raw plastic input tank
    HAL_ULTRASONIC_SHREDDER_OUT = 1,   ///< Shredder output position
    HAL_ULTRASONIC_TANK2_PELLET = 2,   ///< Pellet/shredded plastic tank
    HAL_ULTRASONIC_EXTRUDER_IN  = 3,   ///< Extruder inlet position
    HAL_ULTRASONIC_COUNT        = 4
} HAL_UltrasonicSensor_t;

/**
 * @brief  Initialize all four ultrasonic sensor objects.
 * @note   Must be called once in setup() after MCAL initialization.
 */
void HAL_Ultrasonic_Init(void);

/**
 * @brief  Read distance from a specific ultrasonic sensor.
 * @param  sensor  Which sensor to read (use HAL_UltrasonicSensor_t enum).
 * @return Distance in cm, or HAL_ULTRASONIC_OUT_OF_RANGE if no echo.
 */
float HAL_Ultrasonic_ReadDistance(HAL_UltrasonicSensor_t sensor);

/**
 * @brief  Determine whether material is present at a sensor location.
 * @param  distance  Distance reading from HAL_Ultrasonic_ReadDistance().
 * @return true if material present, false if absent.
 */
bool HAL_Ultrasonic_IsMaterialPresent(float distance);

/**
 * @brief  Convert a distance reading to a human-readable tank status string.
 * @param  distance  Distance reading in cm.
 * @return "full" if material present, "empty" otherwise.
 */
String HAL_Ultrasonic_GetTankStatus(float distance);

#endif // HAL_ULTRASONIC_H
