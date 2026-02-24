/**
 * @file    app_control.h
 * @brief   APP - Control Logic (State Transitions + Relay Control)
 * @details This module is the heart of the application. It:
 *            1. Evaluates incoming commands against current sensor readings
 *            2. Validates preconditions before allowing state changes
 *            3. Drives relay outputs based on the active state
 *            4. Monitors running operations for fault conditions
 *
 * @layer   APP (Application Layer)
 */

#ifndef APP_CONTROL_H
#define APP_CONTROL_H

#include <Arduino.h>
#include "app_statemachine.h"

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize the control module (timers, flags).
 */
void APP_Control_Init(void);

/**
 * @brief  Evaluate commands and sensor data; execute any necessary state
 *         transitions. Call every loop iteration (rate-limited internally).
 */
void APP_Control_HandleStateTransitions(void);

/**
 * @brief  Drive relay outputs to match the active state and commands.
 *         Call every loop iteration after APP_Control_HandleStateTransitions().
 */
void APP_Control_UpdateRelays(void);

/**
 * @brief  Handle the Emergency Stop condition from the main loop.
 *         Forces all relays off and transitions to STATE_EMERGENCY_STOP.
 */
void APP_Control_HandleEmergencyStop(void);

#endif // APP_CONTROL_H
