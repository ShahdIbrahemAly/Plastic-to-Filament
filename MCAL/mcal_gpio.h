/**
 * @file    mcal_gpio.h
 * @brief   MCAL - GPIO Abstraction Layer
 * @details Provides pin definitions and GPIO initialization for all
 *          ESP32 hardware pins used in the Extruder system.
 *          All pin numbers and initial states are defined here.
 *
 * @layer   MCAL (Microcontroller Abstraction Layer)
 */

#ifndef MCAL_GPIO_H
#define MCAL_GPIO_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// Pin Definitions
// ---------------------------------------------------------------------------

// --- Sensor Pins ---
#define PIN_ONE_WIRE_BUS        4   ///< DS18B20 temperature sensor (1-Wire)
#define PIN_ENCODER_CLK        32   ///< Rotary encoder CLK (A) channel
#define PIN_ENCODER_DT         33   ///< Rotary encoder DT (B) channel
#define PIN_EMERGENCY_STOP     35   ///< Emergency stop button (active LOW, INPUT_PULLUP)

// --- Ultrasonic Sensor Pins ---
#define PIN_ULTRASONIC_1_TRIG  13   ///< Tank 1 (Raw Plastic) - Trigger
#define PIN_ULTRASONIC_1_ECHO  12   ///< Tank 1 (Raw Plastic) - Echo
#define PIN_ULTRASONIC_2_TRIG  14   ///< Shredder Output - Trigger
#define PIN_ULTRASONIC_2_ECHO  27   ///< Shredder Output - Echo
#define PIN_ULTRASONIC_3_TRIG  26   ///< Tank 2 (Plastic Pellets) - Trigger
#define PIN_ULTRASONIC_3_ECHO  25   ///< Tank 2 (Plastic Pellets) - Echo
#define PIN_ULTRASONIC_4_TRIG  19   ///< Extruder Inlet - Trigger
#define PIN_ULTRASONIC_4_ECHO  18   ///< Extruder Inlet - Echo

// --- Relay Output Pins ---
#define PIN_RELAY_SHREDDER      5   ///< Shredder motor relay
#define PIN_RELAY_HEATER       16   ///< Heater element relay
#define PIN_RELAY_EXTRUDER     17   ///< Extruder motor relay
// NOTE: PIN_RELAY_PRINTER conflicts with PIN_ONE_WIRE_BUS (both = 4).
//       Reassign one of these pins in hardware before enabling the printer relay.
#define PIN_RELAY_PRINTER       4   ///< 3D Printer relay (WARNING: conflicts with ONE_WIRE_BUS)

// ---------------------------------------------------------------------------
// GPIO Initialization
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize all GPIO pins to their correct modes and default states.
 * @note   Must be called once during system startup, before any HAL or APP
 *         layer initialization.
 */
void MCAL_GPIO_Init(void);

/**
 * @brief  Attach the Emergency Stop ISR to its hardware interrupt pin.
 * @param  isrHandler  Pointer to the ISR function (must be IRAM_ATTR).
 */
void MCAL_GPIO_AttachEmergencyStopISR(void (*isrHandler)(void));

#endif // MCAL_GPIO_H
