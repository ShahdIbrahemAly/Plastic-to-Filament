/**
 * @file    app_control.cpp
 * @brief   APP - Control Logic Implementation
 *
 * @layer   APP (Application Layer)
 */

#include "app_control.h"
#include "app_config.h"
#include "app_commands.h"
#include "app_sensors.h"
#include "app_statemachine.h"
#include "../HAL/hal_relay.h"
#include "../HAL/hal_firebase.h"

// ---------------------------------------------------------------------------
// Private: Extruder inlet absent timer
// ---------------------------------------------------------------------------

static bool          s_extruderAbsentTimerActive = false;
static unsigned long s_extruderAbsentStartTime   = 0;

// ---------------------------------------------------------------------------
// Private: target temperature (may be adjusted by future features)
// ---------------------------------------------------------------------------

static float s_targetTemperature = APP_DEFAULT_TARGET_TEMP_C;

// ---------------------------------------------------------------------------
// Private: check preconditions before entering a state
// ---------------------------------------------------------------------------

static bool checkPreconditions(DeviceState_t targetState)
{
    const SensorData_t& sensors = APP_Sensors_GetData();

    switch (targetState)
    {
        case STATE_SHREDDING:
            if (!sensors.materialRawPresent)
            {
                Serial.println("[Control] Precondition FAIL: No raw material in Tank 1.");
                if (HAL_Firebase_IsReady())
                {
                    HAL_Firebase_SetString(HAL_Firebase_DevicePath("commands/shredder_response/success"), "false");
                    HAL_Firebase_SetString(HAL_Firebase_DevicePath("commands/shredder_response/message"),
                                          "Insufficient raw material in Tank 1.");
                }
                return false;
            }
            return true;

        case STATE_EXTRUDING:
            if (!sensors.materialPelletPresent)
            {
                Serial.println("[Control] Precondition FAIL: No shredded material in Tank 2.");
                if (HAL_Firebase_IsReady())
                {
                    HAL_Firebase_SetString(HAL_Firebase_DevicePath("commands/heater_response/success"),   "false");
                    HAL_Firebase_SetString(HAL_Firebase_DevicePath("commands/heater_response/message"),   "Insufficient shredded material in Tank 2.");
                    HAL_Firebase_SetString(HAL_Firebase_DevicePath("commands/extruder_response/success"), "false");
                    HAL_Firebase_SetString(HAL_Firebase_DevicePath("commands/extruder_response/message"), "Insufficient shredded material in Tank 2.");
                }
                return false;
            }
            return true;

        default:
            return true;
    }
}

// ---------------------------------------------------------------------------
// Private: reset extruder absent timer
// ---------------------------------------------------------------------------

static void resetExtruderAbsentTimer(void)
{
    s_extruderAbsentTimerActive = false;
    s_extruderAbsentStartTime   = 0;
}

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void APP_Control_Init(void)
{
    s_targetTemperature         = APP_DEFAULT_TARGET_TEMP_C;
    s_extruderAbsentTimerActive = false;
    s_extruderAbsentStartTime   = 0;
}

void APP_Control_HandleStateTransitions(void)
{
    DeviceState_t        state   = APP_StateMachine_GetState();
    const SensorData_t&  sensors = APP_Sensors_GetData();

    // --- Handle reset_error command ---
    if (APP_Commands_GetResetError())
    {
        if (state == STATE_ERROR || state == STATE_EMERGENCY_STOP)
        {
            Serial.println("[Control] reset_error received — returning to IDLE.");
            APP_StateMachine_Update(STATE_IDLE);

            // Clear warning node in Firebase
            if (HAL_Firebase_IsReady())
            {
                HAL_Firebase_SetString(HAL_Firebase_DevicePath("warnings/errorCode"),    "None");
                HAL_Firebase_SetString(HAL_Firebase_DevicePath("warnings/errorMessage"), "OK");
                HAL_Firebase_SetBool  (HAL_Firebase_DevicePath("warnings/active"),       false);
            }
        }
        // Always clear the Firebase command flag and local flag
        if (HAL_Firebase_IsReady())
        {
            HAL_Firebase_SetBool(HAL_Firebase_DevicePath("commands/reset_error"), false);
        }
        APP_Commands_ClearResetError();
        state = APP_StateMachine_GetState(); // Refresh after potential transition
    }

    // --- Shredder command ---
    if (APP_Commands_GetShredder() == "on" && state == STATE_IDLE)
    {
        if (checkPreconditions(STATE_SHREDDING))
        {
            APP_StateMachine_Update(STATE_SHREDDING);
        }
        APP_Commands_SetShredder("processed");
    }
    else if (APP_Commands_GetShredder() == "off" && state == STATE_SHREDDING)
    {
        APP_StateMachine_Update(STATE_IDLE);
        APP_Commands_SetShredder("processed");
    }

    // --- Heater + Extruder command (both must be "on" to start extrusion) ---
    if (APP_Commands_GetHeater()   == "on" &&
        APP_Commands_GetExtruder() == "on" &&
        state == STATE_IDLE)
    {
        if (checkPreconditions(STATE_EXTRUDING))
        {
            APP_StateMachine_Update(STATE_EXTRUDING);
            resetExtruderAbsentTimer();
        }
        APP_Commands_SetHeater("processed");
        APP_Commands_SetExtruder("processed");
    }
    else if ((APP_Commands_GetHeater()   == "off" ||
              APP_Commands_GetExtruder() == "off") &&
             state == STATE_EXTRUDING)
    {
        APP_StateMachine_Update(STATE_IDLE);
        APP_Commands_SetHeater("processed");
        APP_Commands_SetExtruder("processed");
        resetExtruderAbsentTimer();
    }

    // Refresh state after command-driven transitions
    state = APP_StateMachine_GetState();

    // -----------------------------------------------------------------------
    // Automatic fault detection while SHREDDING
    // -----------------------------------------------------------------------
    if (state == STATE_SHREDDING && !sensors.materialShredderOut)
    {
        Serial.println("[Control] Shredder output empty — auto-stopping shredder.");
        APP_StateMachine_Update(STATE_IDLE,
                                "SHREDDER_MATERIAL_OUT",
                                "Shredder stopped: no material at output.");
        APP_Commands_SetShredder("off");
        return;
    }

    // -----------------------------------------------------------------------
    // Automatic fault detection while EXTRUDING
    // -----------------------------------------------------------------------
    if (state == STATE_EXTRUDING)
    {
        // Critical over-temperature
        if (sensors.temperature > APP_TEMP_HIGH_SHUTDOWN_C)
        {
            Serial.println("[Control] CRITICAL: Over-temperature! Shutting down.");
            APP_StateMachine_Update(STATE_ERROR,
                                    "TEMP_OVERHEAT",
                                    "Temperature exceeded critical shutdown threshold.");
            return;
        }

        // Temperature dropped too low during active extrusion
        if (sensors.temperature < APP_TEMP_LOW_ERROR_C && !sensors.tempSensorError)
        {
            Serial.println("[Control] ERROR: Temperature too low during extrusion.");
            APP_StateMachine_Update(STATE_ERROR,
                                    "TEMP_TOO_LOW",
                                    "Heater temperature dropped below minimum during extrusion.");
            return;
        }

        // Extruder inlet material absent — 15-minute countdown
        if (sensors.materialExtruderIn)
        {
            resetExtruderAbsentTimer(); // Material restored, cancel timer
        }
        else
        {
            if (!s_extruderAbsentTimerActive)
            {
                s_extruderAbsentStartTime   = millis();
                s_extruderAbsentTimerActive = true;
                Serial.println("[Control] Extruder inlet empty — 15-min shutdown timer started.");
            }
            else if (millis() - s_extruderAbsentStartTime >= APP_EXTRUDER_ABSENT_SHUTDOWN_MS)
            {
                Serial.println("[Control] Extruder inlet empty for 15 min — stopping extrusion.");
                APP_StateMachine_Update(STATE_IDLE,
                                        "MATERIAL_EMPTY_TIMEOUT",
                                        "No shredded material at extruder inlet for 15 minutes.");

                // Notify app that a production run has completed
                if (HAL_Firebase_IsReady())
                {
                    HAL_Firebase_SetBool (HAL_Firebase_DevicePath("status/productionFinished"), true);
                    HAL_Firebase_SetFloat(HAL_Firebase_DevicePath("filament/lastRunLength"),
                                          APP_Sensors_GetData().filamentProduced_m);
                }

                APP_Commands_SetHeater("off");
                APP_Commands_SetExtruder("off");
                resetExtruderAbsentTimer();
            }
        }
    }
    else
    {
        // Not extruding — ensure timer is inactive
        resetExtruderAbsentTimer();
    }
}

void APP_Control_UpdateRelays(void)
{
    DeviceState_t       state       = APP_StateMachine_GetState();
    const SensorData_t& sensors     = APP_Sensors_GetData();
    extern volatile bool g_emergencyStopActive; // Defined in main sketch

    // --- Shredder ---
    bool shredderDesired = (APP_Commands_GetShredder() == "on" &&
                            state == STATE_SHREDDING             &&
                            !g_emergencyStopActive);
    HAL_Relay_Set(HAL_RELAY_SHREDDER, shredderDesired);

    // --- Heater (bang-bang control within the EXTRUDING state) ---
    bool heaterDesired = false;
    if (state == STATE_EXTRUDING && !g_emergencyStopActive && !sensors.tempSensorError)
    {
        // Turn ON below setpoint, turn OFF above setpoint + hysteresis
        bool belowSetpoint = (sensors.temperature < s_targetTemperature + APP_TEMP_HEATER_HYSTERESIS_C);
        bool aboveError    = (sensors.temperature < APP_TEMP_LOW_ERROR_C);
        heaterDesired = belowSetpoint && !aboveError && sensors.temperature > 0.0f;
    }
    HAL_Relay_Set(HAL_RELAY_HEATER, heaterDesired);

    // --- Extruder motor (only when heater has reached target temp) ---
    bool extruderDesired = (APP_Commands_GetExtruder() == "on"        &&
                            state == STATE_EXTRUDING                    &&
                            sensors.temperature >= s_targetTemperature  &&
                            !g_emergencyStopActive);
    HAL_Relay_Set(HAL_RELAY_EXTRUDER, extruderDesired);

    // --- Printer ---
    bool printerDesired = (APP_Commands_GetPrinter() == "start" && !g_emergencyStopActive);
    HAL_Relay_Set(HAL_RELAY_PRINTER, printerDesired);

    // --- Scanner (non-relay — hook your scanner logic here) ---
    String scanCmd = APP_Commands_GetScanner();
    if (scanCmd == "start")
    {
        // TODO: Start scanner process
    }
    else if (scanCmd == "stop")
    {
        // TODO: Stop scanner process
    }

    // Push relay states to Firebase (only if state changed — handled in HAL_Relay_Set)
    HAL_Firebase_UpdateRelayStatus("shredder/active", HAL_Relay_GetState(HAL_RELAY_SHREDDER));
    HAL_Firebase_UpdateRelayStatus("heater/active",   HAL_Relay_GetState(HAL_RELAY_HEATER));
    HAL_Firebase_UpdateRelayStatus("extruder/active", HAL_Relay_GetState(HAL_RELAY_EXTRUDER));
    HAL_Firebase_UpdateRelayStatus("printer/active",  HAL_Relay_GetState(HAL_RELAY_PRINTER));
}

void APP_Control_HandleEmergencyStop(void)
{
    if (APP_StateMachine_GetState() != STATE_EMERGENCY_STOP)
    {
        APP_StateMachine_Update(STATE_EMERGENCY_STOP,
                                "EMERGENCY_STOP",
                                "Physical emergency stop button pressed.");
    }
    // HAL_Relay_AllOff() is called by the ISR and also by APP_StateMachine_Update
}
