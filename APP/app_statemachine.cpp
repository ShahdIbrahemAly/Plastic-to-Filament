/**
 * @file    app_statemachine.cpp
 * @brief   APP - Device State Machine Implementation
 *
 * @layer   APP (Application Layer)
 */

#include "app_statemachine.h"
#include "../HAL/hal_relay.h"
#include "../HAL/hal_firebase.h"

// ---------------------------------------------------------------------------
// Private state
// ---------------------------------------------------------------------------

static DeviceState_t s_currentState  = STATE_INITIALIZING;
static DeviceState_t s_previousState = STATE_INITIALIZING;
static String        s_errorCode     = "";
static String        s_errorDetails  = "";

// ---------------------------------------------------------------------------
// Private: Push status to Firebase
// ---------------------------------------------------------------------------

static void pushStateToFirebase(void)
{
    if (!HAL_Firebase_IsReady()) return;

    // Online flag: true when operating normally
    bool isOnline = (s_currentState == STATE_IDLE      ||
                     s_currentState == STATE_SHREDDING  ||
                     s_currentState == STATE_EXTRUDING);

    HAL_Firebase_SetBool  (HAL_Firebase_DevicePath("status/online"),  isOnline);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("status/current"),
                           APP_StateMachine_StateToString(s_currentState));
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("status/lastSeen"),
                           Firebase.getCurrentTimestamp());

    // Error / warning node
    bool errorActive = (s_currentState == STATE_ERROR ||
                        s_currentState == STATE_EMERGENCY_STOP);

    HAL_Firebase_SetBool  (HAL_Firebase_DevicePath("warnings/active"),
                           errorActive);
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("warnings/errorCode"),
                           errorActive ? s_errorCode    : "None");
    HAL_Firebase_SetString(HAL_Firebase_DevicePath("warnings/errorMessage"),
                           errorActive ? s_errorDetails : "OK");

    // Relay statuses
    HAL_Firebase_UpdateRelayStatus("shredder/active", HAL_Relay_GetState(HAL_RELAY_SHREDDER));
    HAL_Firebase_UpdateRelayStatus("heater/active",   HAL_Relay_GetState(HAL_RELAY_HEATER));
    HAL_Firebase_UpdateRelayStatus("extruder/active", HAL_Relay_GetState(HAL_RELAY_EXTRUDER));
}

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void APP_StateMachine_Init(void)
{
    s_currentState  = STATE_INITIALIZING;
    s_previousState = STATE_INITIALIZING;
    s_errorCode     = "";
    s_errorDetails  = "";
}

void APP_StateMachine_Update(DeviceState_t newState,
                             const String& errorCode,
                             const String& errorDetails)
{
    // Suppress redundant transitions
    if (newState == s_currentState &&
        errorCode == s_errorCode   &&
        errorDetails == s_errorDetails)
    {
        return;
    }

    s_previousState = s_currentState;
    s_currentState  = newState;
    s_errorCode     = errorCode;
    s_errorDetails  = errorDetails;

    Serial.print("[StateMachine] Transition -> ");
    Serial.println(APP_StateMachine_StateToString(s_currentState));

    if (s_errorCode.length() > 0)
    {
        Serial.println("  Error Code:    " + s_errorCode);
        Serial.println("  Error Detail:  " + s_errorDetails);
    }

    // Force all actuators OFF in safe states
    if (s_currentState == STATE_ERROR || s_currentState == STATE_EMERGENCY_STOP)
    {
        HAL_Relay_AllOff();
    }

    pushStateToFirebase();
}

DeviceState_t APP_StateMachine_GetState(void)
{
    return s_currentState;
}

DeviceState_t APP_StateMachine_GetPreviousState(void)
{
    return s_previousState;
}

String APP_StateMachine_StateToString(DeviceState_t state)
{
    switch (state)
    {
        case STATE_INITIALIZING:        return "initializing";
        case STATE_PROVISIONING_AP:     return "provisioning";
        case STATE_CONNECTING_WIFI:     return "connecting_wifi";
        case STATE_CONNECTING_FIREBASE: return "connecting_firebase";
        case STATE_IDLE:                return "idle";
        case STATE_SHREDDING:           return "shredding";
        case STATE_EXTRUDING:           return "extruding";
        case STATE_ERROR:               return "error";
        case STATE_EMERGENCY_STOP:      return "emergency_stop";
        default:                        return "unknown";
    }
}

String APP_StateMachine_GetErrorCode(void)
{
    return s_errorCode;
}
