/**
 * @file    hal_relay.cpp
 * @brief   HAL - Relay Actuator Driver Implementation
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#include "hal_relay.h"
#include "../MCAL/mcal_gpio.h"

// ---------------------------------------------------------------------------
// Private: map relay enum to physical pin
// ---------------------------------------------------------------------------

static const uint8_t s_relayPins[HAL_RELAY_COUNT] = {
    PIN_RELAY_SHREDDER,   // HAL_RELAY_SHREDDER
    PIN_RELAY_HEATER,     // HAL_RELAY_HEATER
    PIN_RELAY_EXTRUDER,   // HAL_RELAY_EXTRUDER
    PIN_RELAY_PRINTER     // HAL_RELAY_PRINTER
};

static const char* s_relayNames[HAL_RELAY_COUNT] = {
    "Shredder", "Heater", "Extruder", "Printer"
};

/// Shadow register — tracks the current state without reading GPIO
static bool s_relayState[HAL_RELAY_COUNT] = {false, false, false, false};

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void HAL_Relay_Set(HAL_Relay_t relay, bool active)
{
    if (relay >= HAL_RELAY_COUNT) return;

    if (s_relayState[relay] != active)
    {
        s_relayState[relay] = active;
        digitalWrite(s_relayPins[relay], active ? HIGH : LOW);
        Serial.printf("[HAL_Relay] %s turned %s\n", s_relayNames[relay], active ? "ON" : "OFF");
    }
}

bool HAL_Relay_GetState(HAL_Relay_t relay)
{
    if (relay >= HAL_RELAY_COUNT) return false;
    return s_relayState[relay];
}

void HAL_Relay_AllOff(void)
{
    for (int i = 0; i < HAL_RELAY_COUNT; i++)
    {
        HAL_Relay_Set((HAL_Relay_t)i, false);
    }
    Serial.println("[HAL_Relay] All relays forced OFF.");
}
