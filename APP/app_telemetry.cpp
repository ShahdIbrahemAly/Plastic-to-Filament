/**
 * @file    app_telemetry.cpp
 * @brief   APP - Periodic Firebase Telemetry Uploader Implementation
 *
 * @layer   APP (Application Layer)
 */

#include "app_telemetry.h"
#include "app_config.h"
#include "app_sensors.h"
#include "app_statemachine.h"
#include "../HAL/hal_firebase.h"
#include "../HAL/hal_wifi.h"

// ---------------------------------------------------------------------------
// Private timers
// ---------------------------------------------------------------------------

static unsigned long s_lastFirebaseUpdate    = 0;
static unsigned long s_lastConnectionCheck   = 0;

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void APP_Telemetry_Init(void)
{
    s_lastFirebaseUpdate  = 0;
    s_lastConnectionCheck = 0;

    if (!HAL_Firebase_IsReady()) return;

    // Write static device metadata to Firebase once at startup
    HAL_Firebase_SetBool  (HAL_Firebase_DevicePath("status/online"),          true);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("status/lastSeen"),        Firebase.getCurrentTimestamp());
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("info/deviceId"),          FB_DEVICE_ID);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("info/deviceType"),        APP_DEVICE_TYPE);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("info/version"),           APP_FIRMWARE_VER);

    Serial.println("[Telemetry] Device info pushed to Firebase.");
}

void APP_Telemetry_Update(void)
{
    DeviceState_t state = APP_StateMachine_GetState();

    // Only upload telemetry in operational and fault states
    bool shouldUpload = (state == STATE_IDLE         ||
                         state == STATE_SHREDDING     ||
                         state == STATE_EXTRUDING     ||
                         state == STATE_ERROR         ||
                         state == STATE_EMERGENCY_STOP);

    if (!shouldUpload || !HAL_Firebase_IsReady()) return;
    if (millis() - s_lastFirebaseUpdate < APP_FIREBASE_UPDATE_INTERVAL_MS) return;
    s_lastFirebaseUpdate = millis();

    const SensorData_t& sensors = APP_Sensors_GetData();

    // Heater / temperature
    HAL_Firebase_SetFloat(HAL_Firebase_DevicePath("heater/currentTemperature"),
                          sensors.temperature);

    // Filament production
    HAL_Firebase_SetFloat(HAL_Firebase_DevicePath("filament/producedLength"),
                          sensors.filamentProduced_m);
    HAL_Firebase_SetFloat(HAL_Firebase_DevicePath("filament/rate"),
                          sensors.filamentRate_m_hr);

    // Tank statuses
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("tanks/tank1/status"),
                           sensors.tank1Status);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("tanks/tank2/status"),
                           sensors.tank2Status);

    // Connection heartbeat
    HAL_Firebase_SetBool  (HAL_Firebase_DevicePath("status/online"),   true);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("status/lastSeen"), Firebase.getCurrentTimestamp());

    // Shredder placeholder (load could be estimated from encoder / current sensor in future)
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("shredder/status"),
                           APP_StateMachine_StateToString(state) == "shredding" ? "running" : "idle");
    HAL_Firebase_SetInt(HAL_Firebase_DevicePath("shredder/load"), 0); // Reserved for future ADC current sensor
}

void APP_Telemetry_CheckConnection(void)
{
    if (millis() - s_lastConnectionCheck < APP_CONNECTION_CHECK_INTERVAL_MS) return;
    s_lastConnectionCheck = millis();

    if (!HAL_WiFi_IsConnected())
    {
        Serial.println("[Telemetry] Wi-Fi disconnected. Reconnecting...");
        if (!HAL_WiFi_Reconnect())
        {
            APP_StateMachine_Update(STATE_ERROR,
                                    "WIFI_RECONNECT_FAIL",
                                    "Failed to reconnect to Wi-Fi after disconnect.");
            return;
        }
    }

    if (!HAL_Firebase_IsReady())
    {
        Serial.println("[Telemetry] Firebase not ready. Reinitializing...");
        // Re-init is handled inside HAL_Firebase_Init; for reconnect, restart is safest
        APP_StateMachine_Update(STATE_ERROR,
                                "FIREBASE_RECONNECT_FAIL",
                                "Firebase connection lost and could not be restored.");
    }
}
