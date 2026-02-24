/**
 * @file    app_statemachine.h
 * @brief   APP - Device State Machine
 * @details Defines all device states and provides the central
 *          updateState() transition function that:
 *            - Logs the transition to Serial
 *            - Forces relays OFF in safe states (ERROR / EMERGENCY_STOP)
 *            - Pushes the new state to Firebase RTDB
 *
 * @layer   APP (Application Layer)
 */

#ifndef APP_STATEMACHINE_H
#define APP_STATEMACHINE_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Device State Enum
// ---------------------------------------------------------------------------

typedef enum {
    STATE_INITIALIZING,         ///< Startup — transitional, never lingers here
    STATE_PROVISIONING_AP,      ///< Wi-Fi captive portal active
    STATE_CONNECTING_WIFI,      ///< Attempting STA connection
    STATE_CONNECTING_FIREBASE,  ///< Authenticating with Firebase
    STATE_IDLE,                 ///< Ready, waiting for commands
    STATE_SHREDDING,            ///< Shredder motor running
    STATE_EXTRUDING,            ///< Heater + extruder motor running
    STATE_ERROR,                ///< Non-recoverable error — all actuators off
    STATE_EMERGENCY_STOP        ///< Physical E-stop pressed — all actuators off
} DeviceState_t;

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize the state machine to STATE_INITIALIZING.
 */
void APP_StateMachine_Init(void);

/**
 * @brief  Perform a state transition.
 * @param  newState       Target state.
 * @param  errorCode      Short error token, e.g. "TEMP_OVERHEAT" (optional).
 * @param  errorDetails   Human-readable detail string (optional).
 * @note   Redundant transitions (same state + same error) are silently ignored
 *         to avoid flooding Firebase with identical writes.
 */
void APP_StateMachine_Update(DeviceState_t newState,
                             const String& errorCode    = "",
                             const String& errorDetails = "");

/**
 * @brief  Get the current device state.
 */
DeviceState_t APP_StateMachine_GetState(void);

/**
 * @brief  Get the state that was active before the most recent transition.
 */
DeviceState_t APP_StateMachine_GetPreviousState(void);

/**
 * @brief  Convert a DeviceState_t to its Firebase-friendly string representation.
 */
String APP_StateMachine_StateToString(DeviceState_t state);

/**
 * @brief  Return the active error code string ("" if none).
 */
String APP_StateMachine_GetErrorCode(void);

#endif // APP_STATEMACHINE_H
