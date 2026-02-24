/**
 * @file    mcal_gpio.cpp
 * @brief   MCAL - GPIO Abstraction Layer Implementation
 *
 * @layer   MCAL (Microcontroller Abstraction Layer)
 */

#include "mcal_gpio.h"

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void MCAL_GPIO_Init(void)
{
    // --- Relay outputs (active HIGH to energize relay) ---
    pinMode(PIN_RELAY_SHREDDER,  OUTPUT);
    pinMode(PIN_RELAY_HEATER,    OUTPUT);
    pinMode(PIN_RELAY_EXTRUDER,  OUTPUT);
    pinMode(PIN_RELAY_PRINTER,   OUTPUT);

    // Ensure all relays start in the OFF (LOW) state
    digitalWrite(PIN_RELAY_SHREDDER,  LOW);
    digitalWrite(PIN_RELAY_HEATER,    LOW);
    digitalWrite(PIN_RELAY_EXTRUDER,  LOW);
    digitalWrite(PIN_RELAY_PRINTER,   LOW);

    // --- Emergency stop button (active LOW with internal pull-up) ---
    pinMode(PIN_EMERGENCY_STOP, INPUT_PULLUP);
}

void MCAL_GPIO_AttachEmergencyStopISR(void (*isrHandler)(void))
{
    attachInterrupt(digitalPinToInterrupt(PIN_EMERGENCY_STOP), isrHandler, FALLING);
}
