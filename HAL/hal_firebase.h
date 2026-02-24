/**
 * @file    hal_firebase.h
 * @brief   HAL - Firebase RTDB Wrapper
 * @details Abstracts Firebase authentication, stream setup, data push,
 *          and token management. The APP layer calls these functions without
 *          needing to know about Firebase library internals.
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#ifndef HAL_FIREBASE_H
#define HAL_FIREBASE_H

#include <Arduino.h>
#include <Firebase_ESP_Client.h>

// ---------------------------------------------------------------------------
// Firebase Project Credentials — Fill in before flashing
// ---------------------------------------------------------------------------

#define FB_API_KEY                  ""  ///< Firebase Web API Key
#define FB_DATABASE_URL             ""  ///< Realtime Database URL (https://...firebaseio.com)
#define FB_SERVICE_ACCOUNT_EMAIL    ""  ///< Service Account client_email
#define FB_SERVICE_ACCOUNT_KEY      ""  ///< Service Account private_key (PEM format)

/// Unique identifier for this physical device — must match app and Firebase rules
#define FB_DEVICE_ID                "device2025"

// ---------------------------------------------------------------------------
// Callback types
// ---------------------------------------------------------------------------

typedef void (*HAL_Firebase_StreamCb_t)(FirebaseStream &stream);
typedef void (*HAL_Firebase_StreamTimeoutCb_t)(bool timeout);

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize Firebase with service-account authentication.
 * @param  commandStreamCb  Callback invoked when the /commands node changes.
 * @param  timeoutCb        Callback invoked when the stream times out.
 * @return true on success, false on authentication failure.
 */
bool HAL_Firebase_Init(HAL_Firebase_StreamCb_t commandStreamCb,
                       HAL_Firebase_StreamTimeoutCb_t timeoutCb);

/**
 * @brief  Check whether Firebase is authenticated and ready for operations.
 */
bool HAL_Firebase_IsReady(void);

/**
 * @brief  Set up a secondary RTDB stream to monitor /wifi credential changes.
 *         Automatically saves and restarts if new credentials are received.
 */
void HAL_Firebase_SetupWifiStream(void);

// ---------------------------------------------------------------------------
// Typed setters — write individual values to the RTDB
// ---------------------------------------------------------------------------

bool HAL_Firebase_SetBool  (const String& path, bool value);
bool HAL_Firebase_SetFloat (const String& path, float value);
bool HAL_Firebase_SetInt   (const String& path, int value);
bool HAL_Firebase_SetString(const String& path, const String& value);

// ---------------------------------------------------------------------------
// Convenience: device-scoped helpers
// ---------------------------------------------------------------------------

/**
 * @brief  Build a fully-qualified RTDB path: "devices/<DEVICE_ID>/<subPath>"
 */
String HAL_Firebase_DevicePath(const String& subPath);

/**
 * @brief  Push a relay active/inactive status to Firebase.
 * @param  relaySubPath  Sub-path under the device node (e.g., "shredder/active").
 * @param  state         true = active.
 */
void HAL_Firebase_UpdateRelayStatus(const char* relaySubPath, bool state);

// ---------------------------------------------------------------------------
// Token status helpers (for logging)
// ---------------------------------------------------------------------------

String HAL_Firebase_GetTokenTypeName(TokenType type);
String HAL_Firebase_GetTokenStatusName(TokenInfo info);

#endif // HAL_FIREBASE_H
