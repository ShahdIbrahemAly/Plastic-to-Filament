/**
 * @file    hal_wifi.cpp
 * @brief   HAL - Wi-Fi Manager Implementation
 *
 * @layer   HAL (Hardware Abstraction Layer)
 */

#include "hal_wifi.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// ---------------------------------------------------------------------------
// Private state
// ---------------------------------------------------------------------------

static String      s_ssid     = "";
static String      s_password = "";
static Preferences s_prefs;
static WebServer   s_apServer(80);
static bool        s_credentialsLoaded = false;

// ---------------------------------------------------------------------------
// Private: AP provisioning HTML pages
// ---------------------------------------------------------------------------

static const char* SETUP_PAGE_HTML = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>ESP32 Wi-Fi Setup</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        body { font-family: Arial, sans-serif; text-align: center; margin-top: 50px; background-color: #f0f2f5; }
        .container { background-color: #ffffff; padding: 30px; border-radius: 10px; max-width: 400px; margin: auto; box-shadow: 0 4px 15px rgba(0,0,0,0.1); border: 1px solid #e0e0e0; }
        h1 { color: #333; margin-bottom: 20px; }
        p { color: #555; margin-bottom: 25px; }
        input[type="text"], input[type="password"] {
            width: calc(100% - 22px); padding: 12px; margin: 10px 0;
            border: 1px solid #ccc; border-radius: 6px;
            box-sizing: border-box; font-size: 16px;
        }
        input[type="submit"] {
            background-color: #007bff; color: white; padding: 12px 20px;
            border: none; border-radius: 6px; cursor: pointer;
            width: 100%; font-size: 18px; margin-top: 20px;
            transition: background-color 0.3s ease;
        }
        input[type="submit"]:hover { background-color: #0056b3; }
        label { display: block; text-align: left; margin-top: 15px; color: #444; font-weight: bold; }
    </style>
</head>
<body>
    <div class="container">
        <h1>ESP32 Wi-Fi Setup</h1>
        <p>Please enter your home Wi-Fi network details.</p>
        <form action="/save" method="get">
            <label for="ssid">Network Name (SSID):</label>
            <input type="text" id="ssid" name="ssid" required><br>
            <label for="password">Password:</label>
            <input type="password" id="password" name="password"><br>
            <input type="submit" value="Connect">
        </form>
    </div>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
// Private: HTTP handlers
// ---------------------------------------------------------------------------

static void handleRoot(void)
{
    s_apServer.send(200, "text/html", SETUP_PAGE_HTML);
}

static void handleSaveWifi(void)
{
    if (!s_apServer.hasArg("ssid") || !s_apServer.hasArg("password"))
    {
        s_apServer.send(400, "text/plain", "SSID or Password missing.");
        return;
    }

    String newSsid     = s_apServer.arg("ssid");
    String newPassword = s_apServer.arg("password");

    Serial.println("[HAL_WiFi] Received SSID: " + newSsid);
    Serial.println("[HAL_WiFi] Password length: " + String(newPassword.length()) + " chars");

    HAL_WiFi_SaveCredentials(newSsid, newPassword);

    String responseHtml = R"rawliteral(
<!DOCTYPE html><html><head>
<title>ESP32 Wi-Fi Setup</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body { font-family: Arial, sans-serif; text-align: center; margin-top: 50px; background-color: #e6f7ff; }
.container { background-color: #fff; padding: 30px; border-radius: 10px; max-width: 400px; margin: auto; box-shadow: 0 4px 15px rgba(0,0,0,0.1); }
h1 { color: #28a745; } p { color: #555; }
</style></head><body>
<div class="container">
<h1>Wi-Fi Credentials Saved!</h1>
<p>Attempting to connect to: )rawliteral" + newSsid + R"rawliteral(</p>
<p>Device will now restart...</p>
</div></body></html>)rawliteral";

    s_apServer.send(200, "text/html", responseHtml);
    delay(2000); // Let browser receive the response before restart

    s_apServer.stop();
    WiFi.softAPdisconnect(true);
    Serial.println("[HAL_WiFi] AP stopped. Restarting...");
    ESP.restart();
}

// ---------------------------------------------------------------------------
// Private: AP mode start
// ---------------------------------------------------------------------------

static void startProvisioningAP(void)
{
    Serial.println("[HAL_WiFi] Starting Wi-Fi provisioning AP...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(HAL_WIFI_AP_SSID, HAL_WIFI_AP_PASSWORD);
    Serial.print("[HAL_WiFi] AP IP: ");
    Serial.println(WiFi.softAPIP());

    s_apServer.on("/",     HTTP_GET, handleRoot);
    s_apServer.on("/save", HTTP_GET, handleSaveWifi);
    s_apServer.begin();
    Serial.println("[HAL_WiFi] AP web server started.");
}

// ---------------------------------------------------------------------------
// Private: STA connect
// ---------------------------------------------------------------------------

static bool connectSTA(void)
{
    Serial.print("[HAL_WiFi] Connecting to: ");
    Serial.println(s_ssid);

    WiFi.mode(WIFI_STA);
    WiFi.begin(s_ssid.c_str(), s_password.c_str());

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
        if (millis() - startTime > HAL_WIFI_CONNECT_TIMEOUT_MS)
        {
            Serial.println("\n[HAL_WiFi] Connection timed out.");
            return false;
        }
    }
    Serial.println("\n[HAL_WiFi] Connected! IP: " + WiFi.localIP().toString());
    return true;
}

// ---------------------------------------------------------------------------
// Public Functions
// ---------------------------------------------------------------------------

bool HAL_WiFi_Init(void)
{
    s_credentialsLoaded = HAL_WiFi_LoadCredentials();

    if (s_credentialsLoaded)
    {
        if (connectSTA())
        {
            return true; // Successfully connected
        }
    }

    // No credentials or connection failed — start AP for provisioning
    startProvisioningAP();
    return false;
}

void HAL_WiFi_HandleAPClient(void)
{
    s_apServer.handleClient();
}

bool HAL_WiFi_Reconnect(void)
{
    if (WiFi.status() == WL_CONNECTED) return true;

    Serial.println("[HAL_WiFi] Reconnecting...");
    WiFi.reconnect();

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
        if (millis() - startTime > HAL_WIFI_RECONNECT_TIMEOUT_MS)
        {
            Serial.println("\n[HAL_WiFi] Reconnect failed.");
            return false;
        }
    }
    Serial.println("\n[HAL_WiFi] Reconnected.");
    return true;
}

bool HAL_WiFi_IsConnected(void)
{
    return (WiFi.status() == WL_CONNECTED);
}

bool HAL_WiFi_LoadCredentials(void)
{
    s_prefs.begin("wifi-creds", true); // read-only
    s_ssid     = s_prefs.getString("ssid",     "");
    s_password = s_prefs.getString("password", "");
    s_prefs.end();

    if (s_ssid.length() > 0)
    {
        Serial.println("[HAL_WiFi] Credentials loaded from NVS. SSID: " + s_ssid);
        return true;
    }
    Serial.println("[HAL_WiFi] No credentials found in NVS.");
    return false;
}

void HAL_WiFi_SaveCredentials(const String& ssid, const String& password)
{
    s_prefs.begin("wifi-creds", false); // read-write
    s_prefs.putString("ssid",     ssid);
    s_prefs.putString("password", password);
    s_prefs.end();
    s_ssid     = ssid;
    s_password = password;
    Serial.println("[HAL_WiFi] Credentials saved to NVS.");
}

void HAL_WiFi_ClearCredentials(void)
{
    s_prefs.begin("wifi-creds", false);
    s_prefs.clear();
    s_prefs.end();
    s_ssid     = "";
    s_password = "";
    Serial.println("[HAL_WiFi] Credentials cleared from NVS.");
}

String HAL_WiFi_GetSSID(void)
{
    return s_ssid;
}
