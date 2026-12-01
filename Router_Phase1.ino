
/*
====================================================
       ESP32 EDUCATIONAL ROUTER PROJECT
====================================================

Hardware : ESP32-WROOM-32U
IDE      : Arduino IDE
WAN      : Huawei B310s-925 Dialog Router
Mode     : Wi-Fi Station (STA)
Phase    : 01 - WAN Connection

Functions:
1. Connect to Dialog Wi-Fi
2. Obtain IP using DHCP
3. Display WAN configuration
4. Display Gateway and DNS
5. Test Internet connectivity
6. Monitor WAN connection
7. Automatic reconnection

====================================================
*/

#include <WiFi.h>
#include <WiFiClient.h>

// ================================================
// 1. DIALOG ROUTER CONFIGURATION
// ================================================

const char* WAN_SSID = "SLT-4G-45FA";

const char* WAN_PASSWORD = "23Yal@100";

// ================================================
// 2. ROUTER CONFIGURATION
// ================================================

const char* ROUTER_HOSTNAME = "ESP32-EDU-ROUTER";

const unsigned long STATUS_INTERVAL = 10000;

unsigned long lastStatusCheck = 0;

bool wasConnected = false;

// ================================================
// 3. DISPLAY WAN INFORMATION
// ================================================

void showWANInformation() {

  Serial.println();
  Serial.println("====================================");
  Serial.println("         WAN INFORMATION");
  Serial.println("====================================");

  Serial.print("SSID          : ");
  Serial.println(WiFi.SSID());

  Serial.print("WAN IP        : ");
  Serial.println(WiFi.localIP());

  Serial.print("Gateway       : ");
  Serial.println(WiFi.gatewayIP());

  Serial.print("Subnet Mask   : ");
  Serial.println(WiFi.subnetMask());

  Serial.print("DNS Server 1  : ");
  Serial.println(WiFi.dnsIP(0));

  Serial.print("DNS Server 2  : ");
  Serial.println(WiFi.dnsIP(1));

  Serial.print("MAC Address   : ");
  Serial.println(WiFi.macAddress());

  Serial.print("Signal RSSI   : ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  Serial.println("====================================");
  Serial.println();
}

// ================================================
// 4. INTERNET CONNECTION TEST
// ================================================

void testInternet() {

  Serial.println();
  Serial.println("Starting Internet Test...");

  WiFiClient client;

  Serial.println("Connecting to example.com...");

  if (client.connect("example.com", 80)) {

    Serial.println("TCP CONNECTION: SUCCESS");

    client.println("GET / HTTP/1.1");
    client.println("Host: example.com");
    client.println("Connection: close");
    client.println();

    unsigned long timeout = millis();

    while (!client.available() &&
           millis() - timeout < 5000) {

      delay(10);
    }

    if (client.available()) {

      Serial.println("HTTP RESPONSE: RECEIVED");

      Serial.println("INTERNET TEST: PASSED");

    } else {

      Serial.println("HTTP RESPONSE: TIMEOUT");

    }

    client.stop();

  } else {

    Serial.println("INTERNET TEST: FAILED");

    Serial.println("Check Dialog Internet.");

  }

  Serial.println();
}

// ================================================
// 5. CONNECT TO DIALOG ROUTER
// ================================================

void connectWAN() {

  Serial.println();
  Serial.println("Connecting to Dialog Router...");

  WiFi.begin(WAN_SSID, WAN_PASSWORD);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - startTime < 30000) {

    Serial.print(".");
    delay(500);
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println();
    Serial.println("WAN CONNECTION SUCCESSFUL!");

    wasConnected = true;

    showWANInformation();

    testInternet();

  } else {

    Serial.println();
    Serial.println("WAN CONNECTION FAILED!");

    Serial.println("Check SSID and Password.");

    wasConnected = false;
  }
}

// ================================================
// 6. SETUP
// ================================================

void setup() {

  Serial.begin(115200);

  delay(1500);

  Serial.println();
  Serial.println("====================================");
  Serial.println("     ESP32 EDUCATIONAL ROUTER");
  Serial.println("====================================");

  Serial.println("Hardware : ESP32-WROOM-32U");

  Serial.println("WAN      : Huawei B310s-925");

  Serial.println("Phase    : 01");

  Serial.println("====================================");

  // Enable Wi-Fi Station Mode

  WiFi.mode(WIFI_STA);

  // Set ESP32 hostname

  WiFi.setHostname(ROUTER_HOSTNAME);

  // Enable automatic reconnection

  WiFi.setAutoReconnect(true);

  // Connect to Dialog

  connectWAN();

}

// ================================================
// 7. CONTINUOUS WAN MONITORING
// ================================================

void loop() {

  if (millis() - lastStatusCheck >= STATUS_INTERVAL) {

    lastStatusCheck = millis();

    if (WiFi.status() == WL_CONNECTED) {

      if (!wasConnected) {

        Serial.println();
        Serial.println("WAN RECONNECTED!");

        wasConnected = true;

        showWANInformation();

        testInternet();

      } else {

        Serial.print("WAN ONLINE");

        Serial.print(" | IP: ");

        Serial.print(WiFi.localIP());

        Serial.print(" | RSSI: ");

        Serial.print(WiFi.RSSI());

        Serial.println(" dBm");

      }

    } else {

      if (wasConnected) {

        Serial.println();
        Serial.println("WAN DISCONNECTED!");

        wasConnected = false;

      }

      Serial.println("WAN OFFLINE - Reconnecting...");

      WiFi.reconnect();

    }

  }

}
