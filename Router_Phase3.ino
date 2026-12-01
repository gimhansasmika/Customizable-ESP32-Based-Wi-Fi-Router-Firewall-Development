
#include <Arduino.h>
#include <WiFi.h>

// =====================================
// ESP32 EDUCATIONAL ROUTER
// PHASE 1 + 2 + 3 + 4
// WAN + LAN + DHCP + NAT
// =====================================

// ---------- WAN SETTINGS ----------
// Replace these with your Huawei Dialog
// router's actual Wi-Fi credentials.

const char* WAN_SSID = "SLT-4G-45FA";
const char* WAN_PASSWORD = "23Yal@100";

// ---------- LAN SETTINGS ----------

const char* AP_SSID = "ESP32-EDU-ROUTER";
const char* AP_PASSWORD = "EduRouter@123";

IPAddress LAN_IP(192, 168, 50, 1);
IPAddress LAN_GATEWAY(192, 168, 50, 1);
IPAddress LAN_SUBNET(255, 255, 255, 0);

// DHCP starts from 192.168.50.2
IPAddress DHCP_START(192, 168, 50, 2);

// DNS supplied to LAN clients
IPAddress LAN_DNS(8, 8, 8, 8);

// ---------- ROUTER SETTINGS ----------

const int MAX_CLIENTS = 4;

const unsigned long STATUS_INTERVAL = 15000;
const unsigned long RECONNECT_INTERVAL = 20000;
const unsigned long NAT_RETRY_INTERVAL = 10000;

unsigned long lastStatusTime = 0;
unsigned long lastReconnectTime = 0;
unsigned long lastNATRetryTime = 0;

volatile bool natEnabled = false;

// =====================================
// PRINT MAC ADDRESS
// =====================================

void printMAC(const uint8_t* mac) {

  for (int i = 0; i < 6; i++) {

    if (mac[i] < 16) {
      Serial.print("0");
    }

    Serial.print(mac[i], HEX);

    if (i < 5) {
      Serial.print(":");
    }
  }
}

// =====================================
// NAT ENABLE FUNCTION
// =====================================

void enableRouterNAT() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (natEnabled) {
    return;
  }

  Serial.println();
  Serial.println("ENABLING NAT...");

  if (WiFi.AP.enableNAPT(true)) {

    natEnabled = true;

    Serial.println("NAT ENABLE SUCCESS");
    Serial.println("INTERNET SHARING READY");

  } else {

    Serial.println("NAT ENABLE FAILED");
    Serial.println("CHECK NAPT SUPPORT");
  }
}

// =====================================
// WIFI EVENT HANDLER
// =====================================

void WiFiEvent(
  arduino_event_id_t event,
  arduino_event_info_t info
) {

  switch (event) {

    // ---------- WAN CONNECTED ----------

    case ARDUINO_EVENT_WIFI_STA_CONNECTED:

      Serial.println();
      Serial.println("WAN WIFI CONNECTED");

      break;

    // ---------- WAN IP RECEIVED ----------

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:

      Serial.println();
      Serial.println("========== WAN ONLINE ==========");

      Serial.print("WAN IP: ");
      Serial.println(WiFi.localIP());

      Serial.print("GATEWAY: ");
      Serial.println(WiFi.gatewayIP());

      Serial.print("DNS: ");
      Serial.println(WiFi.dnsIP());

      Serial.println("================================");

      enableRouterNAT();

      break;

    // ---------- WAN DISCONNECTED ----------

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:

      Serial.println();
      Serial.println("WAN DISCONNECTED");

      if (natEnabled) {

        WiFi.AP.enableNAPT(false);

        natEnabled = false;

        Serial.println("NAT DISABLED");
      }

      break;

    // ---------- LAN CLIENT CONNECTED ----------

    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:

      Serial.println();
      Serial.println("LAN CLIENT CONNECTED");

      Serial.print("MAC: ");

      printMAC(info.wifi_ap_staconnected.mac);

      Serial.println();

      break;

    // ---------- LAN CLIENT DISCONNECTED ----------

    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:

      Serial.println();
      Serial.println("LAN CLIENT DISCONNECTED");

      Serial.print("MAC: ");

      printMAC(info.wifi_ap_stadisconnected.mac);

      Serial.println();

      break;

    // ---------- DHCP IP ASSIGNED ----------

    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED: {

      IPAddress clientIP(
        info.wifi_ap_staipassigned.ip.addr
      );

      Serial.println();
      Serial.println("DHCP IP ASSIGNED");

      Serial.print("CLIENT IP: ");
      Serial.println(clientIP);

      Serial.print("CLIENT MAC: ");

      printMAC(info.wifi_ap_staipassigned.mac);

      Serial.println();

      break;
    }

    default:

      break;
  }
}

// =====================================
// ROUTER STATUS
// =====================================

void printRouterStatus() {

  Serial.println();
  Serial.println("========== ROUTER STATUS ==========");

  // WAN STATUS

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("WAN: CONNECTED");

    Serial.print("WAN IP: ");
    Serial.println(WiFi.localIP());

    Serial.print("GATEWAY: ");
    Serial.println(WiFi.gatewayIP());

    Serial.print("RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

  } else {

    Serial.println("WAN: OFFLINE");
  }

  // LAN STATUS

  Serial.println();

  Serial.println("LAN: ACTIVE");

  Serial.print("LAN IP: ");
  Serial.println(WiFi.softAPIP());

  Serial.print("LAN SSID: ");
  Serial.println(AP_SSID);

  Serial.print("LAN CLIENTS: ");
  Serial.println(WiFi.softAPgetStationNum());

  // NAT STATUS

  Serial.print("NAT: ");

  if (natEnabled) {
    Serial.println("ENABLED");
  } else {
    Serial.println("DISABLED");
  }

  Serial.println("===================================");

}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);

  delay(1500);

  Serial.println();
  Serial.println("===================================");
  Serial.println("   ESP32 EDUCATIONAL ROUTER");
  Serial.println("   PHASE 4 - NAT INTERNET SHARING");
  Serial.println("===================================");

  // Register Wi-Fi events

  WiFi.onEvent(WiFiEvent);

  // Enable simultaneous STA + AP

  Serial.println();
  Serial.println("STARTING WIFI STA + AP...");

  WiFi.mode(WIFI_AP_STA);

  WiFi.setAutoReconnect(true);

  // ---------- CONFIGURE LAN ----------

  Serial.println();
  Serial.println("CONFIGURING LAN...");

  if (!WiFi.softAPConfig(
        LAN_IP,
        LAN_GATEWAY,
        LAN_SUBNET,
        DHCP_START,
        LAN_DNS
      )) {

    Serial.println("LAN CONFIGURATION FAILED");

  } else {

    Serial.println("LAN IP CONFIGURED");
  }

  // ---------- START ACCESS POINT ----------

  if (WiFi.softAP(
        AP_SSID,
        AP_PASSWORD,
        1,
        0,
        MAX_CLIENTS
      )) {

    Serial.println("LAN ACCESS POINT ACTIVE");

  } else {

    Serial.println("LAN ACCESS POINT FAILED");
  }

  Serial.print("LAN IP: ");
  Serial.println(WiFi.softAPIP());

  Serial.print("LAN SSID: ");
  Serial.println(AP_SSID);

  // ---------- CONNECT WAN ----------

  Serial.println();
  Serial.println("CONNECTING TO WAN...");

  WiFi.begin(WAN_SSID, WAN_PASSWORD);

  Serial.println("WAN CONNECTION STARTED");

  Serial.println();
  Serial.println("PHASE 4 ROUTER INITIALIZED");

  Serial.println("WAITING FOR WAN CONNECTION...");

}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  unsigned long currentMillis = millis();

  // ---------- WAN RECONNECTION ----------

  if (WiFi.status() != WL_CONNECTED) {

    if (currentMillis - lastReconnectTime >=
        RECONNECT_INTERVAL) {

      lastReconnectTime = currentMillis;

      Serial.println();
      Serial.println("WAN RECONNECTING...");

      WiFi.reconnect();
    }

  } else {

    // ---------- NAT RETRY ----------

    if (!natEnabled &&
        currentMillis - lastNATRetryTime >=
        NAT_RETRY_INTERVAL) {

      lastNATRetryTime = currentMillis;

      enableRouterNAT();
    }
  }

  // ---------- STATUS MONITOR ----------

  if (currentMillis - lastStatusTime >=
      STATUS_INTERVAL) {

    lastStatusTime = currentMillis;

    printRouterStatus();
  }

  delay(100);
}
