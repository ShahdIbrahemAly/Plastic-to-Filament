/**
 * @file    app_sensors.h
 * @brief   APP - Sensor Data Manager
 * @details Periodically polls all sensors (temperature, ultrasonics, encoder),
 *          updates shared data structures, and pushes warnings to Firebase.
 *
 * @layer   APP (Application Layer)
 */

#ifndef APP_SENSORS_H
#define APP_SENSORS_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Sensor data snapshot — read by other APP modules
// ---------------------------------------------------------------------------

typedef struct {
    // Temperature
    float   temperature;            ///< Current temperature in °C
    bool    tempSensorError;        ///< true if sensor read failed

    // Material presence flags
    bool    materialRawPresent;     ///< Tank 1: raw plastic detected
    bool    materialShredderOut;    ///< Shredder output: material detected
    bool    materialPelletPresent;  ///< Tank 2: shredded pellet detected
    bool    materialExtruderIn;     ///< Extruder inlet: material detected

    // Tank status strings ("full" / "empty")
    String  tank1Status;
    String  tank2Status;

    // Filament production
    long    encoderPulses;          ///< Raw encoder count
    float   filamentProduced_m;     ///< Total filament produced (meters)
    float   filamentRate_m_hr;      ///< Current production rate (m/hr)
} SensorData_t;

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize sensor data structure to safe defaults.
 */
void APP_Sensors_Init(void);

/**
 * @brief  Poll all sensors (rate-limited by APP_SENSOR_READ_INTERVAL_MS).
 *         Updates the shared SensorData_t and pushes warnings to Firebase.
 * @note   Call every loop iteration — the function manages its own timer.
 */
void APP_Sensors_Update(void);

/**
 * @brief  Get a read-only reference to the latest sensor snapshot.
 */
const SensorData_t& APP_Sensors_GetData(void);

#endif // APP_SENSORS_H
