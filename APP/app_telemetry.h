/**
 * @file    app_telemetry.h
 * @brief   APP - Periodic Firebase Telemetry Uploader
 * @details Bundles all sensor readings and device status into periodic
 *          Firebase RTDB writes on a configurable interval.
 *          Separating telemetry from sensor reading and control logic
 *          keeps each module focused on a single responsibility.
 *
 * @layer   APP (Application Layer)
 */

#ifndef APP_TELEMETRY_H
#define APP_TELEMETRY_H

/**
 * @brief  Initializes telemetry timer and pushes device info to Firebase.
 * @note   Call once after Firebase is authenticated.
 */
void APP_Telemetry_Init(void);

/**
 * @brief  Upload sensor data and device status to Firebase.
 *         Rate-limited by APP_FIREBASE_UPDATE_INTERVAL_MS.
 * @note   Call every loop iteration — handles its own timer.
 */
void APP_Telemetry_Update(void);

/**
 * @brief  Check Wi-Fi and Firebase health; attempt reconnection if needed.
 *         Rate-limited by APP_CONNECTION_CHECK_INTERVAL_MS.
 */
void APP_Telemetry_CheckConnection(void);

#endif // APP_TELEMETRY_H
