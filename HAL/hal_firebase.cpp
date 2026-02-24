/**
 * @file    hal_firebase.cpp
 * @brief   HAL - Firebase RTDB Wrapper Implementation
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#include "hal_firebase.h"
#include "hal_wifi.h"   // For HAL_WiFi_SaveCredentials()
#include <Arduino.h>

// ---------------------------------------------------------------------------
// Private Firebase objects
// ---------------------------------------------------------------------------

static FirebaseConfig s_config;
static FirebaseAuth   s_auth;
static FirebaseData   s_fbdo;        ///< General read/write operations
static FirebaseData   s_streamFbdo;  ///< Commands stream listener

// ---------------------------------------------------------------------------
// Private: Token status callback (logging only)
// ---------------------------------------------------------------------------

static void tokenStatusCallback(TokenInfo info)
{
    Serial.printf("[HAL_Firebase] Token — Type: %s | Status: %s\n",
                  Firebase.getTokenInfoTypeName(info.status),
                  Firebase.getTokenInfoStatusName(info.status));
}

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

bool HAL_Firebase_Init(HAL_Firebase_StreamCb_t commandStreamCb,
                       HAL_Firebase_StreamTimeoutCb_t timeoutCb)
{
    s_config.api_key      = FB_API_KEY;
    s_config.database_url = FB_DATABASE_URL;
    s_config.token_status_callback = tokenStatusCallback;

    s_auth.signer.setServiceAccount(FB_SERVICE_ACCOUNT_EMAIL, FB_SERVICE_ACCOUNT_KEY);

    Serial.println("[HAL_Firebase] Authenticating with service account...");
    if (!Firebase.begin(&s_config, &s_auth))
    {
        Serial.println("[HAL_Firebase] Auth failed: " + s_config.signer.signupError.message());
        Serial.println("[HAL_Firebase] Token Type:   " + HAL_Firebase_GetTokenTypeName(s_auth.token.type));
        Serial.println("[HAL_Firebase] Token Status: " + HAL_Firebase_GetTokenStatusName(s_auth.token.status));
        return false;
    }
    Serial.println("[HAL_Firebase] Authenticated successfully.");

    // --- Commands stream ---
    if (!Firebase.RTDB.beginStream(&s_streamFbdo, HAL_Firebase_DevicePath("commands")))
    {
        Serial.println("[HAL_Firebase] Failed to start commands stream: " + s_streamFbdo.errorReason());
    }
    else
    {
        s_streamFbdo.setStreamCallback(commandStreamCb);
        s_streamFbdo.setStreamTimeoutCallback(timeoutCb);
        Serial.println("[HAL_Firebase] Commands stream active.");
    }

    return true;
}

bool HAL_Firebase_IsReady(void)
{
    return Firebase.ready();
}

void HAL_Firebase_SetupWifiStream(void)
{
    if (!Firebase.ready())
    {
        Serial.println("[HAL_Firebase] Cannot set up Wi-Fi stream — Firebase not ready.");
        return;
    }

    Firebase.RTDB.setStreamCallback(&s_streamFbdo, HAL_Firebase_DevicePath("wifi"),
        [](FirebaseStream &stream)
        {
            if (stream.dataType() == "json")
            {
                FirebaseJson     &json = stream.json();
                FirebaseJsonData  ssidResult, passwordResult;

                if (json.get(ssidResult, "ssid") && json.get(passwordResult, "password"))
                {
                    String newSsid     = ssidResult.stringValue;
                    String newPassword = passwordResult.stringValue;

                    if (newSsid != HAL_WiFi_GetSSID())
                    {
                        Serial.println("[HAL_Firebase] New Wi-Fi credentials received. Saving and restarting...");
                        HAL_WiFi_SaveCredentials(newSsid, newPassword);
                        ESP.restart();
                    }
                }
            }
        }
    );
    Serial.println("[HAL_Firebase] Wi-Fi credentials stream active.");
}

// ---------------------------------------------------------------------------
// Typed setters
// ---------------------------------------------------------------------------

bool HAL_Firebase_SetBool(const String& path, bool value)
{
    if (!Firebase.ready()) return false;
    if (!Firebase.setBool(s_fbdo, path, value))
    {
        Serial.println("[HAL_Firebase] setBool failed [" + path + "]: " + s_fbdo.errorReason());
        return false;
    }
    return true;
}

bool HAL_Firebase_SetFloat(const String& path, float value)
{
    if (!Firebase.ready()) return false;
    if (!Firebase.setFloat(s_fbdo, path, value))
    {
        Serial.println("[HAL_Firebase] setFloat failed [" + path + "]: " + s_fbdo.errorReason());
        return false;
    }
    return true;
}

bool HAL_Firebase_SetInt(const String& path, int value)
{
    if (!Firebase.ready()) return false;
    if (!Firebase.setInt(s_fbdo, path, value))
    {
        Serial.println("[HAL_Firebase] setInt failed [" + path + "]: " + s_fbdo.errorReason());
        return false;
    }
    return true;
}

bool HAL_Firebase_SetString(const String& path, const String& value)
{
    if (!Firebase.ready()) return false;
    if (!Firebase.setString(s_fbdo, path, value))
    {
        Serial.println("[HAL_Firebase] setString failed [" + path + "]: " + s_fbdo.errorReason());
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Convenience helpers
// ---------------------------------------------------------------------------

String HAL_Firebase_DevicePath(const String& subPath)
{
    return "devices/" + String(FB_DEVICE_ID) + "/" + subPath;
}

void HAL_Firebase_UpdateRelayStatus(const char* relaySubPath, bool state)
{
    HAL_Firebase_SetBool(HAL_Firebase_DevicePath(relaySubPath), state);
}

// ---------------------------------------------------------------------------
// Token helpers
// ---------------------------------------------------------------------------

String HAL_Firebase_GetTokenTypeName(TokenType type)
{
    switch (type)
    {
        case token_type_undefined:           return "Undefined";
        case token_type_legacy_token:        return "Legacy Token";
        case token_type_id_token:            return "ID Token";
        case token_type_custom_token:        return "Custom Token";
        case token_type_oauth2_access_token: return "OAuth2 Access Token";
        case token_type_service_account:     return "Service Account";
        default:                             return "Unknown";
    }
}

String HAL_Firebase_GetTokenStatusName(TokenInfo info)
{
    switch (info.status)
    {
        case token_status_uninitialized:     return "Uninitialized";
        case token_status_on_request:        return "On Request";
        case token_status_on_signing:        return "On Signing";
        case token_status_on_refresh:        return "On Refresh";
        case token_status_ready:             return "Ready";
        case token_status_authenticated:     return "Authenticated";
        case token_status_disconnected:      return "Disconnected";
        default:                             return "Unknown";
    }
}
