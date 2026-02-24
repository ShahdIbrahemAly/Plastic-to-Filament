# Extruder Firmware — Layered Architecture

A production-quality ESP32 firmware for a plastic recycling and filament extrusion machine. The codebase is organized into three strict architectural layers: **MCAL → HAL → APP**, with a thin `main.ino` entry point that wires them together.

---

## Project Structure

```
ExtruderFirmware/
│
├── main/
│   └── main.ino                   ← Entry point only (setup + loop)
│
├── MCAL/                          ← Microcontroller Abstraction Layer
│   ├── mcal_gpio.h / .cpp         ← Pin definitions + GPIO init
│   └── mcal_uart.h / .cpp         ← Serial / UART init
│
├── HAL/                           ← Hardware Abstraction Layer
│   ├── hal_temperature.h / .cpp   ← DS18B20 1-Wire temperature sensor
│   ├── hal_ultrasonic.h / .cpp    ← 4× HC-SR04 distance sensors
│   ├── hal_encoder.h / .cpp       ← Rotary encoder (filament length)
│   ├── hal_relay.h / .cpp         ← Relay outputs (shredder/heater/extruder/printer)
│   ├── hal_wifi.h / .cpp          ← Wi-Fi STA + AP provisioning + NVS storage
│   └── hal_firebase.h / .cpp      ← Firebase RTDB wrapper + stream setup
│
├── APP/                           ← Application Layer
│   ├── app_config.h               ← All tunable thresholds and timing constants
│   ├── app_statemachine.h / .cpp  ← Device state machine + transitions
│   ├── app_commands.h / .cpp      ← Firebase command parser + storage
│   ├── app_sensors.h / .cpp       ← Sensor polling + warning generation
│   ├── app_control.h / .cpp       ← State transitions + relay control logic
│   └── app_telemetry.h / .cpp     ← Firebase telemetry uploads + connection watchdog
│
└── README.md
```

---

##  Hardware

| Component | Pin(s) | Notes |
|---|---|---|
| DS18B20 Temperature Sensor | GPIO 4 | 1-Wire bus |
| Rotary Encoder (CLK / DT) | GPIO 32 / 33 | FullQuad mode |
| Emergency Stop Button | GPIO 35 | INPUT_PULLUP, active LOW |
| Ultrasonic 1 — Tank 1 Raw (TRIG/ECHO) | GPIO 13 / 12 | |
| Ultrasonic 2 — Shredder Out (TRIG/ECHO) | GPIO 14 / 27 | |
| Ultrasonic 3 — Tank 2 Pellets (TRIG/ECHO) | GPIO 26 / 25 | |
| Ultrasonic 4 — Extruder Inlet (TRIG/ECHO) | GPIO 19 / 18 | |
| Shredder Relay | GPIO 5 | |
| Heater Relay | GPIO 16 | |
| Extruder Motor Relay | GPIO 17 | |
| Printer Relay | GPIO 4 | Conflicts with DS18B20 — reassign before use |

> ** Pin Conflict:** `PIN_RELAY_PRINTER` and `PIN_ONE_WIRE_BUS` are both assigned to GPIO 4 in the original design. Reassign one of them in `mcal_gpio.h` to match your hardware before enabling the printer relay.

---

## ⚙️ Configuration

All tunable values live in a **single file**: [`APP/app_config.h`](APP/app_config.h)

| Constant | Default | Description |
|---|---|---|
| `APP_DEFAULT_TARGET_TEMP_C` | 220 °C | Extrusion setpoint |
| `APP_TEMP_HIGH_WARNING_C` | 240 °C | Warning threshold (reported, no shutdown) |
| `APP_TEMP_HIGH_SHUTDOWN_C` | 260 °C | Critical over-temp → ERROR state |
| `APP_TEMP_LOW_ERROR_C` | 200 °C | Under-temp during extrusion → ERROR state |
| `APP_SENSOR_READ_INTERVAL_MS` | 1 000 ms | Sensor polling rate |
| `APP_FIREBASE_UPDATE_INTERVAL_MS` | 5 000 ms | Telemetry upload rate |
| `APP_EXTRUDER_ABSENT_SHUTDOWN_MS` | 15 min | Auto-stop if inlet is empty |

Calibration constants (sensor-specific):
- `HAL_ULTRASONIC_MATERIAL_THRESHOLD_CM` in [`HAL/hal_ultrasonic.h`](HAL/hal_ultrasonic.h)
- `HAL_ENCODER_PULSES_PER_METER` in [`HAL/hal_encoder.h`](HAL/hal_encoder.h)

---

##  Firebase Setup

1. Open [`HAL/hal_firebase.h`](HAL/hal_firebase.h).
2. Fill in your project credentials:

```cpp
#define FB_API_KEY                  "your-api-key"
#define FB_DATABASE_URL             "https://your-project.firebaseio.com"
#define FB_SERVICE_ACCOUNT_EMAIL    "your-service-account@...gserviceaccount.com"
#define FB_SERVICE_ACCOUNT_KEY      "-----BEGIN PRIVATE KEY-----\n...\n-----END PRIVATE KEY-----\n"
#define FB_DEVICE_ID                "device2025"
```

3. Ensure the device ID matches your Firebase RTDB rules and your mobile app.

---

##  Wi-Fi Provisioning

On first boot (or when no credentials are stored), the device starts an **Access Point**:

- **SSID:** `Extruder_Setup_AP`  
- **Password:** *(open / none)*

Connect to this AP and navigate to **http://192.168.4.1** to enter your home Wi-Fi credentials. The device saves them to NVS and restarts automatically.

---

##  Device State Machine

```
INITIALIZING
    │
    ├─ no credentials ──→ PROVISIONING_AP
    │
    └─ credentials found
            │
            ├─ Wi-Fi fail ──→ PROVISIONING_AP
            │
            └─ Wi-Fi OK
                    │
                    ├─ Firebase fail ──→ ERROR
                    │
                    └─ Firebase OK ──→ IDLE
                                        │
                               ┌────────┴────────┐
                          shredder=on        heater+extruder=on
                               │                  │
                           SHREDDING          EXTRUDING
                               │                  │
                    (material gone)    (overheat / material timeout)
                               └────────┬──────────┘
                                     ERROR
                                        │
                                  reset_error cmd
                                        │
                                      IDLE

         [ANY STATE] ──── E-Stop ──→ EMERGENCY_STOP ──── reset_error ──→ IDLE
```

---

##  Required Libraries

Install via Arduino Library Manager or PlatformIO:

| Library | Purpose |
|---|---|
| `Firebase ESP Client` | Firebase RTDB + Auth |
| `ArduinoJson` | JSON parsing |
| `OneWire` | DS18B20 bus |
| `DallasTemperature` | DS18B20 driver |
| `NewPing` | HC-SR04 ultrasonic |
| `ESP32Encoder` | Rotary encoder |

---

##  Safety Features

| Feature | Mechanism |
|---|---|
| **Emergency Stop** | Hardware interrupt (IRAM_ATTR ISR) — cuts all relays in microseconds |
| **Over-temperature shutdown** | Automatic transition to ERROR_STATE at 260 °C |
| **Under-temperature shutdown** | Automatic transition to ERROR_STATE if temperature drops < 200 °C during extrusion |
| **Shredder empty stop** | Auto-stops shredder when sensor 2 detects no output material |
| **Extruder inlet timeout** | Stops extrusion after 15 minutes of no material at the inlet |
| **Safe state relay control** | All relays forced OFF on ERROR or EMERGENCY_STOP transition |

---

##  Architecture Principles

| Layer | Responsibility | May Call |
|---|---|---|
| **MCAL** | Register/pin level: pinMode, attachInterrupt, Serial.begin | Hardware only |
| **HAL** | Device drivers: sensor reads, relay writes, Wi-Fi, Firebase | MCAL |
| **APP** | Business logic: state machine, commands, control, telemetry | HAL (never MCAL directly) |
| **Main** | setup() + loop() wiring only | APP + HAL init functions |

This separation ensures that swapping a sensor, changing a pin, or moving to a different microcontroller only requires changes in the relevant MCAL/HAL files — the APP layer is untouched.

---

##  Notes & Known Issues

- **GPIO 4 conflict**: The printer relay and the DS18B20 sensor share GPIO 4. Reassign `PIN_RELAY_PRINTER` in `mcal_gpio.h` before using the printer relay.
- The `shredderLoad` value is currently a placeholder (`0`). A current-sensing ADC input would be needed to populate this meaningfully.
- Scanner functionality has placeholder hooks in `app_control.cpp` — implement per your hardware.
