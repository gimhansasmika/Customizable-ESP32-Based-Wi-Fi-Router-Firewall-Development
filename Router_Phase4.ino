
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

const char* WAN_SSID = "SLT-4G-45FA";
const char* WAN_PASSWORD = "23Yal@100";

const char* AP_SSID = "ESP32-EDU-ROUTER";
const char* AP_PASSWORD = "EduRouter@123";

IPAddress LAN_IP(192, 168, 50, 1);
IPAddress LAN_GATEWAY(192, 168, 50, 1);
IPAddress LAN_SUBNET(255, 255, 255, 0);
IPAddress DHCP_START(192, 168, 50, 2);
IPAddress LAN_DNS(8, 8, 8, 8);

const int MAX_CLIENTS = 4;

WebServer server(80);

bool natEnabled = false;
unsigned long bootTime;

String macToString(const uint8_t* mac) {
  char buffer[18];
  snprintf(buffer, sizeof(buffer),
    "%02X:%02X:%02X:%02X:%02X:%02X",
    mac[0], mac[1], mac[2],
    mac[3], mac[4], mac[5]);
  return String(buffer);
}

String statusPage() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta http-equiv="refresh" content="10">
<title>ESP32 EDU ROUTER</title>
<style>
body{font-family:Arial;background:#101827;color:white;
margin:0;padding:20px}
.container{max-width:650px;margin:auto}
.card{background:#1e293b;padding:18px;margin:12px 0;
border-radius:12px}
h1{color:#38bdf8}
.green{color:#4ade80}
.red{color:#f87171}
table{width:100%;border-collapse:collapse}
td,th{padding:10px;text-align:left;border-bottom:1px solid #475569}
.small{color:#94a3b8}
</style>
</head>
<body>
<div class="container">
<h1>ESP32 EDU ROUTER</h1>
<p class="small">Network Management Dashboard</p>
<div class="card">
<h3>WAN STATUS</h3>
<p class="green">)rawliteral";

  html += WiFi.status() == WL_CONNECTED
      ? "CONNECTED" : "DISCONNECTED";

  html += R"rawliteral(</p>
<p>WAN IP: )rawliteral";
  html += WiFi.localIP().toString();

  html += R"rawliteral(</p>
<p>Gateway: )rawliteral";
  html += WiFi.gatewayIP().toString();

  html += R"rawliteral(</p>
<p>Signal: )rawliteral";
  html += String(WiFi.RSSI());
  html += R"rawliteral( dBm</p>
</div>
<div class="card">
<h3>LAN STATUS</h3>
<p>LAN IP: )rawliteral";
  html += WiFi.softAPIP().toString();

  html += R"rawliteral(</p>
<p>SSID: )rawliteral";
  html += AP_SSID;

  html += R"rawliteral(</p>
<p>Connected clients: )rawliteral";
  html += String(WiFi.softAPgetStationNum());

  html += R"rawliteral(</p>
</div>
<div class="card">
<h3>NAT STATUS</h3>
<p class="green">)rawliteral";
  html += natEnabled ? "ENABLED" : "DISABLED";

  html += R"rawliteral(</p>
</div>
<div class="card">
<h3>ROUTER INFORMATION</h3>
<p>Uptime: )rawliteral";
  html += String((millis() - bootTime) / 1000);
  html += R"rawliteral( seconds</p>
<p>Max clients: )rawliteral";
  html += String(MAX_CLIENTS);
  html += R"rawliteral(</p>
</div>
<div class="card">
<h3>CONNECTED DEVICES</h3>
<p>Client count: )rawliteral";
  html += String(WiFi.softAPgetStationNum());
  html += R"rawliteral(</p>
<p class="small">Detailed client IP and MAC monitoring
will be added in the next dashboard upgrade.</p>
</div>
<p class="small">ESP32 Educational Router | Phase 5</p>
</div>
</body>
</html>
)rawliteral";

  return html;
}

void handleRoot() {
  server.send(200, "text/html", statusPage());
}

void handleNotFound() {
  server.send(404, "text/plain", "Page not found");
}

void enableRouterNAT() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (natEnabled) return;

  if (WiFi.AP.enableNAPT(true)) {
    natEnabled = true;
    Serial.println("NAT ENABLED");
  } else {
    Serial.println("NAT ENABLE FAILED");
  }
}

void WiFiEvent(WiFiEvent_t event,
               WiFiEventInfo_t info) {

  switch (event) {

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println("WAN CONNECTED");
      Serial.println(WiFi.localIP());
      enableRouterNAT();
      break;

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println("WAN DISCONNECTED");
      if (natEnabled) {
        WiFi.AP.enableNAPT(false);
        natEnabled = false;
      }
      break;

    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      Serial.println("LAN CLIENT CONNECTED");
      break;

    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      Serial.println("LAN CLIENT DISCONNECTED");
      break;

    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  bootTime = millis();

  Serial.println();
  Serial.println("ESP32 EDU ROUTER");
  Serial.println("PHASE 5 STARTING");

  WiFi.onEvent(WiFiEvent);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);

  WiFi.softAPConfig(
    LAN_IP,
    LAN_GATEWAY,
    LAN_SUBNET,
    DHCP_START,
    LAN_DNS
  );

  if (WiFi.softAP(
      AP_SSID,
      AP_PASSWORD,
      1,
      0,
      MAX_CLIENTS)) {
    Serial.println("LAN AP STARTED");
  } else {
    Serial.println("AP START FAILED");
  }

  WiFi.begin(WAN_SSID, WAN_PASSWORD);

  server.on("/", HTTP_GET, handleRoot);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("WEB SERVER STARTED");
  Serial.println("Dashboard: http://192.168.50.1");
}

void loop() {
  server.handleClient();

  static unsigned long lastReconnect = 0;

  if (WiFi.status() != WL_CONNECTED &&
      millis() - lastReconnect >= 20000) {
    lastReconnect = millis();
    WiFi.reconnect();
  }

  if (WiFi.status() == WL_CONNECTED && !natEnabled) {
    enableRouterNAT();
  }

  delay(2);
}
