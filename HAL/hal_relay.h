/**
 * @file    hal_relay.h
 * @brief   HAL - Relay Actuator Driver
 * @details Controls the four relay outputs (Shredder, Heater, Extruder,
 *          Printer) and provides a named enum to avoid using raw pin numbers
 *          in application code.
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#ifndef HAL_RELAY_H
#define HAL_RELAY_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Relay identifier enum
// ---------------------------------------------------------------------------
typedef enum {
    HAL_RELAY_SHREDDER  = 0,
    HAL_RELAY_HEATER    = 1,
    HAL_RELAY_EXTRUDER  = 2,
    HAL_RELAY_PRINTER   = 3,
    HAL_RELAY_COUNT     = 4
} HAL_Relay_t;

/**
 * @brief  Set a relay to ON or OFF.
 * @param  relay   Which relay to control (HAL_Relay_t).
 * @param  active  true = energize relay (ON), false = de-energize (OFF).
 */
void HAL_Relay_Set(HAL_Relay_t relay, bool active);

/**
 * @brief  Read the current commanded state of a relay.
 * @param  relay  Which relay to query.
 * @return true if relay is currently ON.
 */
bool HAL_Relay_GetState(HAL_Relay_t relay);

/**
 * @brief  Force all relays OFF immediately.
 * @note   Called during Emergency Stop and Error states.
 */
void HAL_Relay_AllOff(void);

#endif // HAL_RELAY_H
