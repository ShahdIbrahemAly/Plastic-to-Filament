/**
 * @file    hal_wifi.h
 * @brief   HAL - Wi-Fi Manager
 * @details Handles Wi-Fi connection lifecycle:
 *            - Loading / saving credentials from Non-Volatile Storage (NVS)
 *            - Connecting to a home network in STA mode
 *            - Falling back to Provisioning AP mode for first-time setup
 *            - Re-connection on disconnect
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#ifndef HAL_WIFI_H
#define HAL_WIFI_H

#include <Arduino.h>

// ---------------------------------------------------------------------------
// AP Configuration
// ---------------------------------------------------------------------------

/// SSID broadcast by the device when entering provisioning (AP) mode
#define HAL_WIFI_AP_SSID        "Extruder_Setup_AP"
/// AP password — empty string means open network
#define HAL_WIFI_AP_PASSWORD    ""

/// Connection timeout in milliseconds before falling back to AP mode
#define HAL_WIFI_CONNECT_TIMEOUT_MS     20000UL
/// Reconnection attempt timeout in milliseconds
#define HAL_WIFI_RECONNECT_TIMEOUT_MS   30000UL

// ---------------------------------------------------------------------------
// Callbacks (implemented in APP layer or main)
// ---------------------------------------------------------------------------

/**
 * @brief  Initialize the Wi-Fi subsystem.
 * @note   Loads stored credentials and attempts connection.
 *         Starts AP provisioning mode if no credentials or connection fails.
 * @return true if connected to Wi-Fi, false if AP mode started.
 */
bool HAL_WiFi_Init(void);

/**
 * @brief  Handle any pending web server requests (call in loop during AP mode).
 */
void HAL_WiFi_HandleAPClient(void);

/**
 * @brief  Attempt to reconnect Wi-Fi if the connection has dropped.
 * @return true if connected (or was already connected), false on failure.
 */
bool HAL_WiFi_Reconnect(void);

/**
 * @brief  Check whether the device is currently connected to Wi-Fi.
 * @return true if WL_CONNECTED.
 */
bool HAL_WiFi_IsConnected(void);

/**
 * @brief  Load Wi-Fi credentials (SSID + password) from NVS.
 * @return true if valid credentials were found, false otherwise.
 */
bool HAL_WiFi_LoadCredentials(void);

/**
 * @brief  Save Wi-Fi credentials to NVS.
 * @param  ssid      Network SSID string.
 * @param  password  Network password string.
 */
void HAL_WiFi_SaveCredentials(const String& ssid, const String& password);

/**
 * @brief  Clear stored Wi-Fi credentials from NVS.
 */
void HAL_WiFi_ClearCredentials(void);

/**
 * @brief  Get the currently stored SSID.
 */
String HAL_WiFi_GetSSID(void);

#endif // HAL_WIFI_H
