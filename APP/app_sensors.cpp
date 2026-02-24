/**
 * @file    app_sensors.cpp
 * @brief   APP - Sensor Data Manager Implementation
 *
 * @layer   APP (Application Layer)
 */

#include "app_sensors.h"
#include "app_config.h"
#include "../HAL/hal_temperature.h"
#include "../HAL/hal_ultrasonic.h"
#include "../HAL/hal_encoder.h"
#include "../HAL/hal_firebase.h"

// ---------------------------------------------------------------------------
// Private state
// ---------------------------------------------------------------------------

static SensorData_t    s_data;
static unsigned long   s_lastSensorReadTime    = 0;
static unsigned long   s_lastRateCalcTime      = 0;
static long            s_lastFilamentPulses    = 0;

// ---------------------------------------------------------------------------
// Private: push warning flags to Firebase
// ---------------------------------------------------------------------------

static void pushWarningsToFirebase(void)
{
    if (!HAL_Firebase_IsReady()) return;

    HAL_Firebase_SetBool(HAL_Firebase_DevicePath("warnings/tempSensorError"),
                         s_data.tempSensorError);

    HAL_Firebase_SetBool(HAL_Firebase_DevicePath("warnings/highTemp"),
                         (!s_data.tempSensorError && s_data.temperature > APP_TEMP_HIGH_WARNING_C));

    HAL_Firebase_SetBool(HAL_Firebase_DevicePath("warnings/lowTemp"),
                         (!s_data.tempSensorError && s_data.temperature < APP_TEMP_LOW_ERROR_C));

    bool anyMaterialLow = (!s_data.materialRawPresent     ||
                           !s_data.materialPelletPresent  ||
                           !s_data.materialExtruderIn);
    HAL_Firebase_SetBool(HAL_Firebase_DevicePath("warnings/materialLow"), anyMaterialLow);
}

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void APP_Sensors_Init(void)
{
    memset(&s_data, 0, sizeof(s_data));
    s_data.temperature  = 0.0f;
    s_data.tank1Status  = "empty";
    s_data.tank2Status  = "empty";
    s_lastSensorReadTime = 0;
    s_lastRateCalcTime   = 0;
    s_lastFilamentPulses = 0;
}

void APP_Sensors_Update(void)
{
    if (millis() - s_lastSensorReadTime < APP_SENSOR_READ_INTERVAL_MS) return;
    s_lastSensorReadTime = millis();

    // --- Temperature ---
    float tempReading = HAL_Temperature_ReadCelsius();
    s_data.tempSensorError = (tempReading == HAL_TEMP_READ_ERROR);
    if (!s_data.tempSensorError)
    {
        s_data.temperature = tempReading;
    }

    // --- Ultrasonic sensors ---
    float dist1 = HAL_Ultrasonic_ReadDistance(HAL_ULTRASONIC_TANK1_RAW);
    s_data.materialRawPresent = HAL_Ultrasonic_IsMaterialPresent(dist1);
    s_data.tank1Status        = HAL_Ultrasonic_GetTankStatus(dist1);

    float dist2 = HAL_Ultrasonic_ReadDistance(HAL_ULTRASONIC_SHREDDER_OUT);
    s_data.materialShredderOut = HAL_Ultrasonic_IsMaterialPresent(dist2);

    float dist3 = HAL_Ultrasonic_ReadDistance(HAL_ULTRASONIC_TANK2_PELLET);
    s_data.materialPelletPresent = HAL_Ultrasonic_IsMaterialPresent(dist3);
    s_data.tank2Status           = HAL_Ultrasonic_GetTankStatus(dist3);

    float dist4 = HAL_Ultrasonic_ReadDistance(HAL_ULTRASONIC_EXTRUDER_IN);
    s_data.materialExtruderIn = HAL_Ultrasonic_IsMaterialPresent(dist4);

    // --- Filament encoder ---
    long currentPulses         = HAL_Encoder_GetPulseCount();
    s_data.encoderPulses       = currentPulses;
    s_data.filamentProduced_m  = HAL_Encoder_PulsesToMeters(currentPulses);

    // --- Production rate (meters/hour) ---
    if (millis() - s_lastRateCalcTime >= APP_RATE_CALC_INTERVAL_MS)
    {
        long  deltaP = currentPulses - s_lastFilamentPulses;
        float deltaM = HAL_Encoder_PulsesToMeters(deltaP);
        float deltaT = (float)(millis() - s_lastRateCalcTime) / 1000.0f; // seconds

        s_data.filamentRate_m_hr = (deltaT > 0.0f) ? (deltaM / deltaT) * 3600.0f : 0.0f;

        s_lastFilamentPulses = currentPulses;
        s_lastRateCalcTime   = millis();
    }

    // --- Debug output ---
    Serial.printf("[Sensors] Temp: %.2f°C | Tank1: %s | Tank2: %s | "
                  "Filament: %.2fm | Rate: %.2f m/hr\n",
                  s_data.temperature,
                  s_data.tank1Status.c_str(),
                  s_data.tank2Status.c_str(),
                  s_data.filamentProduced_m,
                  s_data.filamentRate_m_hr);

    pushWarningsToFirebase();
}

const SensorData_t& APP_Sensors_GetData(void)
{
    return s_data;
}
