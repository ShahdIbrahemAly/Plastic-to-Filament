/**
 * @file    main.ino
 * @brief   Extruder Firmware — Main Entry Point
 *
 * @details This file contains only setup() and loop(). All logic lives in
 *          the layered modules:
 *
 *          MCAL  →  mcal_gpio, mcal_uart
 *          HAL   →  hal_temperature, hal_ultrasonic, hal_encoder,
 *                   hal_relay, hal_wifi, hal_firebase
 *          APP   →  app_config, app_statemachine, app_commands,
 *                   app_sensors, app_control, app_telemetry
 *
 * @layer   Main (entry point only — no business logic)
 */

// ---------------------------------------------------------------------------
// MCAL includes
// ---------------------------------------------------------------------------
#include "MCAL/mcal_gpio.h"
#include "MCAL/mcal_uart.h"

// ---------------------------------------------------------------------------
// HAL includes
// ---------------------------------------------------------------------------
#include "HAL/hal_temperature.h"
#include "HAL/hal_ultrasonic.h"
#include "HAL/hal_encoder.h"
#include "HAL/hal_relay.h"
#include "HAL/hal_wifi.h"
#include "HAL/hal_firebase.h"

// ---------------------------------------------------------------------------
// APP includes
// ---------------------------------------------------------------------------
#include "APP/app_config.h"
#include "APP/app_statemachine.h"
#include "APP/app_commands.h"
#include "APP/app_sensors.h"
#include "APP/app_control.h"
#include "APP/app_telemetry.h"

// ---------------------------------------------------------------------------
// Emergency Stop — ISR-safe global flag
// Declared volatile so the compiler never caches it in a register.
// Used by app_control.cpp via extern.
// ---------------------------------------------------------------------------
volatile bool g_emergencyStopActive          = false;
volatile bool g_firebaseUpdateNeededAfterISR = false;

// ---------------------------------------------------------------------------
// Emergency Stop ISR
// Must be placed in IRAM (fast RAM) on ESP32.
// Keep as short as possible — only set flags and cut power.
// ---------------------------------------------------------------------------
void IRAM_ATTR emergencyStopISR(void)
{
    g_emergencyStopActive          = true;
    g_firebaseUpdateNeededAfterISR = true;

    // Immediately de-energize all relays without waiting for the main loop
    digitalWrite(PIN_RELAY_SHREDDER, LOW);
    digitalWrite(PIN_RELAY_HEATER,   LOW);
    digitalWrite(PIN_RELAY_EXTRUDER, LOW);
    digitalWrite(PIN_RELAY_PRINTER,  LOW);
}

// ---------------------------------------------------------------------------
// setup()
// ---------------------------------------------------------------------------
void setup(void)
{
    // 1 — MCAL: Serial + GPIO
    MCAL_UART_Init();
    MCAL_GPIO_Init();
    MCAL_GPIO_AttachEmergencyStopISR(emergencyStopISR);

    Serial.println("=== Extruder Firmware v" APP_FIRMWARE_VER " ===");

    // 2 — APP: State machine
    APP_StateMachine_Init();
    APP_Commands_Init();
    APP_Control_Init();
    APP_Sensors_Init();

    // 3 — HAL: Sensors
    HAL_Temperature_Init();
    HAL_Ultrasonic_Init();
    HAL_Encoder_Init();

    // 4 — HAL: Wi-Fi (blocks until connected or AP mode starts)
    APP_StateMachine_Update(STATE_CONNECTING_WIFI);
    bool wifiConnected = HAL_WiFi_Init();

    if (!wifiConnected)
    {
        // AP provisioning mode started — loop() will call HAL_WiFi_HandleAPClient()
        APP_StateMachine_Update(STATE_PROVISIONING_AP);
        return;
    }

    // 5 — HAL: Firebase authentication
    APP_StateMachine_Update(STATE_CONNECTING_FIREBASE);
    bool firebaseOk = HAL_Firebase_Init(APP_Commands_StreamCallback,
                                        APP_Commands_StreamTimeoutCallback);

    if (!firebaseOk)
    {
        APP_StateMachine_Update(STATE_ERROR,
                                "FIREBASE_AUTH_ERROR",
                                "Firebase authentication failed with service account.");
        return;
    }

    // 6 — APP: Telemetry init (writes device info to Firebase)
    HAL_Firebase_SetupWifiStream();
    APP_Telemetry_Init();

    APP_StateMachine_Update(STATE_IDLE);
    Serial.println("[Main] System ready.");
}

// ---------------------------------------------------------------------------
// loop()
// ---------------------------------------------------------------------------
void loop(void)
{
    // --- Highest priority: Emergency Stop ---
    if (g_emergencyStopActive)
    {
        if (g_firebaseUpdateNeededAfterISR && HAL_Firebase_IsReady())
        {
            APP_Control_HandleEmergencyStop();
            g_firebaseUpdateNeededAfterISR = false;
        }
        delay(100); // Yield; prevents watchdog reset while halted
        return;     // Skip all normal logic until reset_error command
    }

    // --- State-based dispatch ---
    DeviceState_t state = APP_StateMachine_GetState();

    switch (state)
    {
        case STATE_PROVISIONING_AP:
            HAL_WiFi_HandleAPClient();
            break;

        case STATE_CONNECTING_WIFI:
        case STATE_CONNECTING_FIREBASE:
        case STATE_INITIALIZING:
            // These are transient — setup() handles them; nothing to do in loop
            break;

        case STATE_IDLE:
        case STATE_SHREDDING:
        case STATE_EXTRUDING:
            APP_Sensors_Update();
            APP_Control_HandleStateTransitions();
            APP_Control_UpdateRelays();
            APP_Telemetry_Update();
            APP_Telemetry_CheckConnection();
            break;

        case STATE_ERROR:
            // Relays are already off (set in updateState).
            // Wait here; app can issue reset_error command to recover.
            Serial.println("[Main] In ERROR state. Waiting for reset_error command...");
            delay(5000);
            break;

        case STATE_EMERGENCY_STOP:
            Serial.println("[Main] EMERGENCY STOP active. All actuators off. Awaiting reset.");
            delay(1000);
            break;

        default:
            break;
    }
}
