/**
 * @file    hal_encoder.h
 * @brief   HAL - Rotary Encoder Driver (Filament Length / Rate)
 * @details Wraps the ESP32Encoder library to track filament production
 *          length and calculate production rate.
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#ifndef HAL_ENCODER_H
#define HAL_ENCODER_H

#include <Arduino.h>

/// Encoder pulses counted per 1 meter of filament produced — calibrate per machine
#define HAL_ENCODER_PULSES_PER_METER  1000.0f

/**
 * @brief  Initialize the rotary encoder on its two configured pins.
 * @note   Must be called once in setup() after MCAL initialization.
 */
void HAL_Encoder_Init(void);

/**
 * @brief  Get total raw pulse count since last reset.
 * @return Signed 64-bit pulse count.
 */
long HAL_Encoder_GetPulseCount(void);

/**
 * @brief  Convert a raw pulse count to meters of filament.
 * @param  pulses  Raw encoder pulse count.
 * @return Filament length in meters.
 */
float HAL_Encoder_PulsesToMeters(long pulses);

/**
 * @brief  Reset the encoder pulse count to zero.
 */
void HAL_Encoder_Reset(void);

#endif // HAL_ENCODER_H
