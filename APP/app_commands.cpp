/**
 * @file    app_commands.cpp
 * @brief   APP - Firebase Command Handler Implementation
 *
 * @layer   APP (Application Layer)
 */

#include "app_commands.h"

// ---------------------------------------------------------------------------
// Private command state
// ---------------------------------------------------------------------------

static String s_shredderCmd  = "off";
static String s_heaterCmd    = "off";
static String s_extruderCmd  = "off";
static String s_scannerCmd   = "stop";
static String s_printerCmd   = "stop";
static bool   s_resetError   = false;

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

void APP_Commands_Init(void)
{
    s_shredderCmd = "off";
    s_heaterCmd   = "off";
    s_extruderCmd = "off";
    s_scannerCmd  = "stop";
    s_printerCmd  = "stop";
    s_resetError  = false;
}

void APP_Commands_StreamCallback(FirebaseStream &stream)
{
    if (stream.dataType() != "json") return;

    FirebaseJson     &json = stream.json();
    FirebaseJsonData  result;

    if (json.get(result, "shredder"))
    {
        s_shredderCmd = result.stringValue;
        Serial.println("[Commands] shredder -> " + s_shredderCmd);
    }
    if (json.get(result, "heater"))
    {
        s_heaterCmd = result.stringValue;
        Serial.println("[Commands] heater -> " + s_heaterCmd);
    }
    if (json.get(result, "extruder"))
    {
        s_extruderCmd = result.stringValue;
        Serial.println("[Commands] extruder -> " + s_extruderCmd);
    }
    if (json.get(result, "scanner"))
    {
        s_scannerCmd = result.stringValue;
        Serial.println("[Commands] scanner -> " + s_scannerCmd);
    }
    if (json.get(result, "printer"))
    {
        s_printerCmd = result.stringValue;
        Serial.println("[Commands] printer -> " + s_printerCmd);
    }
    if (json.get(result, "reset_error"))
    {
        s_resetError = result.boolValue;
        Serial.println("[Commands] reset_error -> " + String(s_resetError ? "true" : "false"));
    }
}

void APP_Commands_StreamTimeoutCallback(bool timeout)
{
    if (timeout)
    {
        Serial.println("[Commands] Stream timed out — Firebase will attempt to re-establish.");
    }
}

// ---------------------------------------------------------------------------
// Getters
// ---------------------------------------------------------------------------

String APP_Commands_GetShredder(void)    { return s_shredderCmd; }
String APP_Commands_GetHeater(void)      { return s_heaterCmd;   }
String APP_Commands_GetExtruder(void)    { return s_extruderCmd; }
String APP_Commands_GetScanner(void)     { return s_scannerCmd;  }
String APP_Commands_GetPrinter(void)     { return s_printerCmd;  }
bool   APP_Commands_GetResetError(void)  { return s_resetError;  }

// ---------------------------------------------------------------------------
// Setters (mark as processed)
// ---------------------------------------------------------------------------

void APP_Commands_SetShredder(const String& value) { s_shredderCmd = value; }
void APP_Commands_SetHeater  (const String& value) { s_heaterCmd   = value; }
void APP_Commands_SetExtruder(const String& value) { s_extruderCmd = value; }
void APP_Commands_ClearResetError(void)            { s_resetError  = false; }
