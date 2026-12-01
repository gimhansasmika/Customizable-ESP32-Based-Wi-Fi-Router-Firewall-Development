#include <WiFi.h>

// ==========================================
// ESP32 EDUCATIONAL ROUTER - PHASE 2
// WAN: Wi-Fi Station (STA)
// LAN: Wi-Fi Access Point (AP)
// NAT: NOT ENABLED
// ==========================================

// 1. WAN SETTINGS - Huawei Dialog Router
const char* WAN_SSID = "SLT-4G-45FA";
const char* WAN_PASSWORD = "23Yal@100";

// 2. LAN SETTINGS - ESP32 Access Point
const char* LAN_SSID = "ESP32-EDU-ROUTER";
const char* LAN_PASSWORD = "EduRouter@123";

// 3. LAN Network Configuration
IPAddress LAN_IP(192, 168, 50, 1);
IPAddress LAN_GATEWAY(192, 168, 50, 1);
IPAddress LAN_SUBNET(255, 255, 255, 0);

// Timing
unsigned long lastStatusTime = 0;
unsigned long lastReconnectTime = 0;

void printWANStatus() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WAN STATUS : ONLINE");
    Serial.print("WAN IP     : ");
    Serial.println(WiFi.localIP());

    Serial.print("WAN Gateway: ");
    Serial.println(WiFi.gatewayIP());

    Serial.print("WAN RSSI   : ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("WAN STATUS : OFFLINE");
  }
}

void printLANStatus() {
  Serial.println("LAN STATUS : ACCESS POINT ACTIVE");

  Serial.print("LAN SSID   : ");
  Serial.println(LAN_SSID);

  Serial.print("LAN IP     : ");
  Serial.println(WiFi.softAPIP());

  Serial.print("LAN Clients: ");
  Serial.println(WiFi.softAPgetStationNum());
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("====================================");
  Serial.println("     ESP32 EDUCATIONAL ROUTER");
  Serial.println("====================================");
  Serial.println("Hardware : ESP32-WROOM-32U");
  Serial.println("Phase    : 02");
  Serial.println("Mode     : STA + AP");
  Serial.println("NAT      : DISABLED");
  Serial.println("====================================");

  // ----------------------------------------
  // STEP 1: Enable simultaneous STA + AP mode
  // ----------------------------------------
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname("ESP32-EDU-ROUTER");
  WiFi.setAutoReconnect(true);

  // ----------------------------------------
  // STEP 2: Connect to Huawei WAN router
  // ----------------------------------------
  Serial.println();
  Serial.println("Connecting to Dialog Router...");

  WiFi.begin(WAN_SSID, WAN_PASSWORD);

  unsigned long startAttempt = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startAttempt < 30000) {
    Serial.print(".");
    delay(500);
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WAN CONNECTION SUCCESSFUL!");
    printWANStatus();
  } else {
    Serial.println("WAN CONNECTION NOT AVAILABLE.");
    Serial.println("AP will still be started.");
  }

  // ----------------------------------------
  // STEP 3: Configure ESP32 LAN IP
  // ----------------------------------------
  Serial.println();
  Serial.println("Configuring LAN Network...");

  if (!WiFi.softAPConfig(LAN_IP, LAN_GATEWAY, LAN_SUBNET)) {
    Serial.println("LAN IP CONFIGURATION FAILED!");
  } else {
    Serial.println("LAN IP CONFIGURATION SUCCESSFUL!");
  }

  // ----------------------------------------
  // STEP 4: Start ESP32 Wi-Fi Access Point
  // ----------------------------------------
  Serial.println();
  Serial.println("Starting ESP32 Wi-Fi Access Point...");

  // Channel 1 is requested initially.
  // In STA + AP mode, the upstream router's
  // channel takes priority when STA connects.
  bool apStarted = WiFi.softAP(
    LAN_SSID,
    LAN_PASSWORD,
    1,      // Wi-Fi channel
    0,      // SSID visible
    4       // Maximum connected clients
  );

  if (apStarted) {
    Serial.println("LAN ACCESS POINT STARTED!");
  } else {
    Serial.println("LAN ACCESS POINT FAILED!");
  }

  // ----------------------------------------
  // STEP 5: Display final configuration
  // ----------------------------------------
  Serial.println();
  Serial.println("====================================");
  Serial.println("       PHASE 2 CONFIGURATION");
  Serial.println("====================================");

  printWANStatus();
  Serial.println();
  printLANStatus();

  Serial.println();
  Serial.println("NAT STATUS : DISABLED");
  Serial.println("Internet sharing is NOT active yet.");
  Serial.println("====================================");
}

void loop() {

  // ----------------------------------------
  // STEP 6: WAN auto-reconnection
  // ----------------------------------------
  if (WiFi.status() != WL_CONNECTED) {

    if (millis() - lastReconnectTime >= 15000) {
      lastReconnectTime = millis();

      Serial.println();
      Serial.println("WAN disconnected. Reconnecting...");
      WiFi.reconnect();
    }
  }

  // ----------------------------------------
  // STEP 7: Display status every 10 seconds
  // ----------------------------------------
  if (millis() - lastStatusTime >= 10000) {
    lastStatusTime = millis();

    Serial.println();
    Serial.println("========== ROUTER STATUS ==========");

    printWANStatus();
    printLANStatus();

    Serial.println("NAT STATUS : DISABLED");
    Serial.println("===================================");
  }
}