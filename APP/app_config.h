/**
 * @file    app_config.h
 * @brief   APP - Central Configuration & Threshold Definitions
 * @details Single location for all application-level constants that an
 *          integrator might need to tune without touching logic code.
 *
 * @layer   APP (Application Layer)
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

// ---------------------------------------------------------------------------
// Temperature Configuration (°C)
// ---------------------------------------------------------------------------

/// Default setpoint — heater targets this temperature
#define APP_DEFAULT_TARGET_TEMP_C       220.0f

/// Warning threshold — reported to app but operation continues
#define APP_TEMP_HIGH_WARNING_C         240.0f

/// Critical shutdown threshold — triggers ERROR_STATE
#define APP_TEMP_HIGH_SHUTDOWN_C        260.0f

/// Minimum acceptable temperature during extrusion — below this triggers ERROR_STATE
#define APP_TEMP_LOW_ERROR_C            200.0f

/// Hysteresis band above target: heater stays OFF while temp < target + this value
#define APP_TEMP_HEATER_HYSTERESIS_C    5.0f

// ---------------------------------------------------------------------------
// Timing Configuration (milliseconds)
// ---------------------------------------------------------------------------

/// How often sensors are polled
#define APP_SENSOR_READ_INTERVAL_MS         1000UL

/// How often data is pushed to Firebase
#define APP_FIREBASE_UPDATE_INTERVAL_MS     5000UL

/// How often connection health is checked
#define APP_CONNECTION_CHECK_INTERVAL_MS   10000UL

/// How often the filament production rate is recalculated
#define APP_RATE_CALC_INTERVAL_MS           1000UL

/// Time the extruder inlet can be empty before automatic shutdown
#define APP_EXTRUDER_ABSENT_SHUTDOWN_MS    (15UL * 60UL * 1000UL)  ///< 15 minutes

// ---------------------------------------------------------------------------
// Device Identity
// ---------------------------------------------------------------------------

#define APP_DEVICE_TYPE     "extruder"
#define APP_FIRMWARE_VER    "2.0"

#endif // APP_CONFIG_H
