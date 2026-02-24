/**
 * @file    hal_encoder.cpp
 * @brief   HAL - Rotary Encoder Driver Implementation
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#include "hal_encoder.h"
#include "../MCAL/mcal_gpio.h"
#include <ESP32Encoder.h>

// ---------------------------------------------------------------------------
// Private encoder instance
// ---------------------------------------------------------------------------

static ESP32Encoder s_encoder;

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void HAL_Encoder_Init(void)
{
    // attachFullQuad provides the highest resolution (4x pulses per detent)
    s_encoder.attachFullQuad(PIN_ENCODER_CLK, PIN_ENCODER_DT);
    s_encoder.clearCount();
    Serial.println("[HAL_Encoder] Rotary encoder initialized (FullQuad mode).");
}

long HAL_Encoder_GetPulseCount(void)
{
    return (long)s_encoder.getCount();
}

float HAL_Encoder_PulsesToMeters(long pulses)
{
    return (float)pulses / HAL_ENCODER_PULSES_PER_METER;
}

void HAL_Encoder_Reset(void)
{
    s_encoder.clearCount();
    Serial.println("[HAL_Encoder] Encoder count reset to zero.");
}
