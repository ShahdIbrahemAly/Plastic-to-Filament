/**
 * @file    mcal_uart.cpp
 * @brief   MCAL - UART Abstraction Layer Implementation
 *
 * @layer   MCAL (Microcontroller Abstraction Layer)
 */

#include "mcal_uart.h"

void MCAL_UART_Init(void)
{
    Serial.begin(MCAL_UART_BAUD_RATE);
    delay(100); // Allow the port to stabilize before first print
}
