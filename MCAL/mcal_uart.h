/**
 * @file    mcal_uart.h
 * @brief   MCAL - UART (Serial) Abstraction Layer
 * @details Wraps Serial port initialization so baud rate is defined in one
 *          place and higher layers do not depend on the Arduino Serial object
 *          directly.
 *
 * @layer   MCAL (Microcontroller Abstraction Layer)
 */

#ifndef MCAL_UART_H
#define MCAL_UART_H

#include <Arduino.h>

/// Debug serial baud rate
#define MCAL_UART_BAUD_RATE 115200

/**
 * @brief  Initialize the UART (Serial) peripheral.
 * @note   Call once at the very start of setup().
 */
void MCAL_UART_Init(void);

#endif // MCAL_UART_H
