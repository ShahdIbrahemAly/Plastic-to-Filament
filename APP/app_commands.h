/**
 * @file    app_commands.h
 * @brief   APP - Firebase Command Handler
 * @details Stores the latest commands received via the Firebase RTDB stream
 *          and exposes getters/setters used by the control and state-machine modules.
 *
 * @layer   APP (Application Layer)
 */

#ifndef APP_COMMANDS_H
#define APP_COMMANDS_H

#include <Arduino.h>
#include <Firebase_ESP_Client.h>

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize all command strings to their default "off/stop" values.
 */
void APP_Commands_Init(void);

/**
 * @brief  Firebase stream callback — parses the JSON payload and updates
 *         stored command variables. Register this with HAL_Firebase_Init().
 */
void APP_Commands_StreamCallback(FirebaseStream &stream);

/**
 * @brief  Firebase stream timeout callback — logs the timeout event.
 */
void APP_Commands_StreamTimeoutCallback(bool timeout);

// ---------------------------------------------------------------------------
// Command getters
// ---------------------------------------------------------------------------

String APP_Commands_GetShredder(void);
String APP_Commands_GetHeater(void);
String APP_Commands_GetExtruder(void);
String APP_Commands_GetScanner(void);
String APP_Commands_GetPrinter(void);
bool   APP_Commands_GetResetError(void);

// ---------------------------------------------------------------------------
// Command setters (used internally to mark a command as processed)
// ---------------------------------------------------------------------------

void APP_Commands_SetShredder(const String& value);
void APP_Commands_SetHeater  (const String& value);
void APP_Commands_SetExtruder(const String& value);
void APP_Commands_ClearResetError(void);

#endif // APP_COMMANDS_H
