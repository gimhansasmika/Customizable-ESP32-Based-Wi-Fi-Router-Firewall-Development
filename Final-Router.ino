
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiUdp.h>
#include <esp_wifi.h>
#include <ctype.h>

// =====================================================
// ESP32 EDUCATIONAL ROUTER - PHASE 6
// Arduino ESP32 Core 3.3.4
// =====================================================

// ---------------- WAN SETTINGS ----------------

const char* WAN_SSID = "SLT-4G-45FA";
const char* WAN_PASSWORD = "23Yal@100";

// ---------------- LAN SETTINGS ----------------

const char* AP_SSID = "ESP32-EDU-ROUTER";
const char* AP_PASSWORD = "EduRouter@123";

IPAddress LAN_IP(192, 168, 50, 1);
IPAddress LAN_GATEWAY(192, 168, 50, 1);
IPAddress LAN_SUBNET(255, 255, 255, 0);
IPAddress DHCP_START(192, 168, 50, 2);

// Advertise ESP32 itself as DNS server
IPAddress LAN_DNS(192, 168, 50, 1);

// Upstream DNS server
IPAddress UPSTREAM_DNS(8, 8, 8, 8);

const int MAX_CLIENTS = 4;
const int MAX_BLOCKED_MACS = 10;
const int MAX_BLOCKED_DOMAINS = 20;

// ---------------- SERVER ----------------

WebServer server(80);
WiFiUDP dnsServer;
WiFiUDP dnsUpstream;

// ---------------- FIREWALL DATA ----------------

String blockedMACs[MAX_BLOCKED_MACS];
int blockedMACCount = 0;

String blockedDomains[MAX_BLOCKED_DOMAINS];
int blockedDomainCount = 0;

String firewallLogs[15];
int logCount = 0;

bool natEnabled = false;

unsigned long lastWANCheck = 0;
unsigned long lastClientCheck = 0;
unsigned long lastLogRefresh = 0;

// =====================================================
// LOGGING
// =====================================================

void addLog(String message) {
  Serial.println("[FIREWALL] " + message);

  firewallLogs[logCount % 15] =
      String(millis() / 1000) + "s - " + message;

  logCount++;
}

// =====================================================
// MAC ADDRESS FUNCTIONS
// =====================================================

bool isMACBlocked(String mac) {
  mac.toUpperCase();

  for (int i = 0; i < blockedMACCount; i++) {
    if (blockedMACs[i] == mac) {
      return true;
    }
  }

  return false;
}

bool validMAC(String mac) {
  if (mac.length() != 17) return false;

  for (int i = 0; i < 17; i++) {
    if (i % 3 == 2) {
      if (mac[i] != ':') return false;
    } else {
      if (!isxdigit(mac[i])) return false;
    }
  }

  return true;
}

void blockMAC(String mac) {
  mac.toUpperCase();

  if (!validMAC(mac)) return;

  if (isMACBlocked(mac)) return;

  if (blockedMACCount >= MAX_BLOCKED_MACS) return;

  blockedMACs[blockedMACCount++] = mac;

  addLog("MAC BLOCKED: " + mac);
}

void unblockMAC(String mac) {
  mac.toUpperCase();

  for (int i = 0; i < blockedMACCount; i++) {
    if (blockedMACs[i] == mac) {
      for (int j = i; j < blockedMACCount - 1; j++) {
        blockedMACs[j] = blockedMACs[j + 1];
      }

      blockedMACCount--;
      addLog("MAC UNBLOCKED: " + mac);
      return;
    }
  }
}

// =====================================================
// CLIENT MONITORING AND MAC ENFORCEMENT
// =====================================================


void monitorClients() {
  wifi_sta_list_t stationList = {};

  if (esp_wifi_ap_get_sta_list(&stationList) != ESP_OK) {
    return;
  }

  for (int i = 0; i < stationList.num; i++) {

    String mac = "";

    for (int j = 0; j < 6; j++) {
      if (j > 0) mac += ":";

      if (stationList.sta[i].mac[j] < 16) {
        mac += "0";
      }

      mac += String(stationList.sta[i].mac[j], HEX);
    }

    mac.toUpperCase();

    if (isMACBlocked(mac)) {

      uint16_t aid = 0;

      esp_err_t result = esp_wifi_ap_get_sta_aid(
        stationList.sta[i].mac,
        &aid
      );

      if (result == ESP_OK && aid > 0) {

        if (esp_wifi_deauth_sta(aid) == ESP_OK) {
          addLog("BLOCKED DEVICE DISCONNECTED: " + mac);
        }

      }
    }
  }
}


// =====================================================
// DOMAIN FILTERING
// =====================================================

bool isDomainBlocked(String domain) {
  domain.toLowerCase();

  for (int i = 0; i < blockedDomainCount; i++) {
    String blocked = blockedDomains[i];

    if (domain == blocked) {
      return true;
    }

    // Also block subdomains
    if (domain.endsWith("." + blocked)) {
      return true;
    }
  }

  return false;
}

void blockDomain(String domain) {
  domain.trim();
  domain.toLowerCase();

  if (domain.length() == 0 || domain.length() > 253) return;

  for (int i = 0; i < domain.length(); i++) {
    char c = domain[i];

    if (!(isalnum(c) || c == '-' || c == '.')) return;
  }

  if (isDomainBlocked(domain)) return;

  if (blockedDomainCount >= MAX_BLOCKED_DOMAINS) return;

  blockedDomains[blockedDomainCount++] = domain;

  addLog("DOMAIN BLOCKED: " + domain);
}

void unblockDomain(String domain) {
  domain.trim();
  domain.toLowerCase();

  for (int i = 0; i < blockedDomainCount; i++) {
    if (blockedDomains[i] == domain) {
      for (int j = i; j < blockedDomainCount - 1; j++) {
        blockedDomains[j] = blockedDomains[j + 1];
      }

      blockedDomainCount--;

      addLog("DOMAIN UNBLOCKED: " + domain);
      return;
    }
  }
}

// =====================================================
// DNS QUERY NAME PARSER
// =====================================================

bool extractDNSName(uint8_t* packet, int length, String &domain) {
  if (length < 17) return false;

  int qdCount = (packet[4] << 8) | packet[5];

  if (qdCount < 1) return false;

  int pos = 12;
  domain = "";

  while (pos < length) {
    uint8_t labelLength = packet[pos++];

    if (labelLength == 0) {
      break;
    }

    // Reject compressed names and invalid labels
    if ((labelLength & 0xC0) != 0) return false;

    if (labelLength > 63 || pos + labelLength > length) {
      return false;
    }

    if (domain.length() > 0) domain += ".";

    for (int i = 0; i < labelLength; i++) {
      char c = (char)packet[pos++];

      domain += (char)tolower((unsigned char)c);
    }

    if (domain.length() > 253) return false;
  }

  if (pos + 4 > length) return false;

  return domain.length() > 0;
}

// =====================================================
// DNS FILTER / FORWARDER
// =====================================================

void processDNS() {
  int packetSize = dnsServer.parsePacket();

  if (packetSize <= 0) return;

  if (packetSize > 512) return;

  uint8_t query[512];

  int len = dnsServer.read(query, sizeof(query));

  if (len < 17) return;

  IPAddress clientIP = dnsServer.remoteIP();
  uint16_t clientPort = dnsServer.remotePort();

  String domain;

  if (!extractDNSName(query, len, domain)) {
    addLog("INVALID DNS QUERY");
    return;
  }

  // ---------------- BLOCKED DOMAIN ----------------

  if (isDomainBlocked(domain)) {
    uint8_t response[512];

    memcpy(response, query, len);

    // Set QR and RA; preserve opcode and RD
    response[2] = (query[2] & 0x79) | 0x80;
    response[3] = (query[3] & 0x70) | 0x80 | 0x03;

    // NXDOMAIN: no answers or additional records
    response[6] = 0;
    response[7] = 0;
    response[8] = 0;
    response[9] = 0;
    response[10] = 0;
    response[11] = 0;

    dnsServer.beginPacket(clientIP, clientPort);
    dnsServer.write(response, len);
    dnsServer.endPacket();

    addLog("DNS BLOCKED: " + domain);

    return;
  }

  // ---------------- FORWARD DNS ----------------

  dnsUpstream.flush();

  if (!dnsUpstream.beginPacket(UPSTREAM_DNS, 53)) {
    addLog("DNS UPSTREAM ERROR");
    return;
  }

  dnsUpstream.write(query, len);

  if (!dnsUpstream.endPacket()) {
    addLog("DNS REQUEST FAILED");
    return;
  }

  unsigned long start = millis();

  while (millis() - start < 1500) {
    int responseSize = dnsUpstream.parsePacket();

    if (responseSize > 0) {
      if (responseSize > 512) return;

      uint8_t response[512];

      int responseLen =
          dnsUpstream.read(response, sizeof(response));

      if (responseLen > 0) {
        dnsServer.beginPacket(clientIP, clientPort);
        dnsServer.write(response, responseLen);
        dnsServer.endPacket();
      }

      return;
    }

    delay(1);
  }

  addLog("DNS TIMEOUT: " + domain);
}

// =====================================================
// WAN / NAT MANAGEMENT
// =====================================================

void enableNAT() {
  if (WiFi.status() == WL_CONNECTED && !natEnabled) {
    WiFi.AP.enableNAPT(true);

    natEnabled = true;

    addLog("NAPT ENABLED");
  }
}

void disableNAT() {
  if (natEnabled) {
    WiFi.AP.enableNAPT(false);

    natEnabled = false;

    addLog("NAPT DISABLED");
  }
}

void checkWAN() {
  if (WiFi.status() == WL_CONNECTED) {
    enableNAT();
    return;
  }

  disableNAT();

  if (millis() - lastWANCheck >= 15000) {
    lastWANCheck = millis();

    addLog("WAN RECONNECTING");

    WiFi.disconnect();
    WiFi.begin(WAN_SSID, WAN_PASSWORD);
  }
}

// =====================================================
// DASHBOARD
// =====================================================

String dashboardHTML() {
  String html;

  html += "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<title>ESP32 Educational Router</title>";

  html += "<style>";
  html += "body{font-family:Arial;background:#101827;color:white;padding:15px}";
  html += ".card{background:#1e293b;padding:15px;margin:12px 0;border-radius:10px}";
  html += "input{padding:10px;width:90%;margin:5px 0}";
  html += "button{padding:10px;background:#16a34a;color:white;border:0;margin:5px}";
  html += ".danger{background:#dc2626}";
  html += "</style></head><body>";

  html += "<h2>ESP32 EDUCATIONAL ROUTER</h2>";
  html += "<h3>PHASE 6 - FIREWALL MANAGEMENT</h3>";

  html += "<div class='card'><h3>WAN STATUS</h3>";

  html += "WAN: ";
  html += WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED";

  html += "<br>WAN IP: ";
  html += WiFi.localIP().toString();

  html += "<br>Gateway: ";
  html += WiFi.gatewayIP().toString();

  html += "<br>RSSI: ";
  html += String(WiFi.RSSI());

  html += " dBm</div>";

  html += "<div class='card'><h3>LAN STATUS</h3>";

  html += "LAN IP: ";
  html += LAN_IP.toString();

  html += "<br>SSID: ";
  html += AP_SSID;

  html += "<br>Connected clients: ";
  html += String(WiFi.softAPgetStationNum());

  html += "<br>NAT: ";
  html += natEnabled ? "ENABLED" : "DISABLED";

  html += "</div>";

  // MAC BLOCKING
  html += "<div class='card'><h3>MAC FILTERING</h3>";

  html += "<form action='/blockmac'>";
  html += "<input name='mac' placeholder='AA:BB:CC:DD:EE:FF' required>";
  html += "<button class='danger'>BLOCK MAC</button></form>";

  html += "<h4>Blocked MAC addresses</h4>";

  for (int i = 0; i < blockedMACCount; i++) {
    html += blockedMACs[i];

    html += " <a style='color:#86efac' href='/unblockmac?mac=";
    html += blockedMACs[i];
    html += "'>UNBLOCK</a><br>";
  }

  // DOMAIN FILTERING
  html += "</div><div class='card'><h3>DNS DOMAIN FILTERING</h3>";

  html += "<form action='/blockdomain'>";
  html += "<input name='domain' placeholder='example.com' required>";
  html += "<button class='danger'>BLOCK DOMAIN</button></form>";

  html += "<h4>Blocked domains</h4>";

  for (int i = 0; i < blockedDomainCount; i++) {
    html += blockedDomains[i];

    html += " <a style='color:#86efac' href='/unblockdomain?domain=";
    html += blockedDomains[i];
    html += "'>UNBLOCK</a><br>";
  }

  html += "</div>";

  // FIREWALL LOGS
  html += "<div class='card'><h3>FIREWALL LOGS</h3>";

  int count = min(logCount, 15);

  for (int i = 0; i < count; i++) {
    int index = (logCount - count + i) % 15;

    html += firewallLogs[index];
    html += "<br>";
  }

  html += "</div>";

  html += "<p>ESP32 Educational Router - Phase 6</p>";
  html += "</body></html>";

  return html;
}

// =====================================================
// WEB SERVER ROUTES
// =====================================================

void setupWebServer() {

  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", dashboardHTML());
  });

  server.on("/blockmac", HTTP_GET, []() {
    if (server.hasArg("mac")) {
      blockMAC(server.arg("mac"));
    }

    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/unblockmac", HTTP_GET, []() {
    if (server.hasArg("mac")) {
      unblockMAC(server.arg("mac"));
    }

    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/blockdomain", HTTP_GET, []() {
    if (server.hasArg("domain")) {
      blockDomain(server.arg("domain"));
    }

    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.on("/unblockdomain", HTTP_GET, []() {
    if (server.hasArg("domain")) {
      unblockDomain(server.arg("domain"));
    }

    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.onNotFound([]() {
    server.send(404, "text/plain", "Page not found");
  });

  server.begin();

  addLog("WEB DASHBOARD STARTED");
}

// =====================================================
// SETUP
// =====================================================

void setup() {
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("==================================");
  Serial.println("ESP32 EDUCATIONAL ROUTER");
  Serial.println("PHASE 6 - FIREWALL");
  Serial.println("==================================");

  // Start simultaneous STA + AP
  WiFi.mode(WIFI_AP_STA);

  WiFi.setAutoReconnect(true);

  // Configure LAN
  WiFi.softAPConfig(
    LAN_IP,
    LAN_GATEWAY,
    LAN_SUBNET,
    DHCP_START,
    LAN_DNS
  );

  WiFi.softAP(
    AP_SSID,
    AP_PASSWORD,
    1,
    0,
    MAX_CLIENTS
  );

  Serial.println("LAN ACCESS POINT STARTED");
  Serial.print("LAN IP: ");
  Serial.println(WiFi.softAPIP());

  // Connect WAN
  Serial.println("CONNECTING TO DIALOG WAN...");

  WiFi.begin(WAN_SSID, WAN_PASSWORD);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WAN CONNECTED");

    Serial.print("WAN IP: ");
    Serial.println(WiFi.localIP());

    Serial.print("WAN GATEWAY: ");
    Serial.println(WiFi.gatewayIP());

    enableNAT();
  } else {
    Serial.println("WAN NOT CONNECTED - RETRY ENABLED");
  }

  // Start local DNS service
  dnsServer.begin(53);
  dnsUpstream.begin(0);

  Serial.println("DNS FILTER STARTED");

  // Start dashboard
  setupWebServer();

  Serial.println("----------------------------------");
  Serial.println("PHASE 6 READY");
  Serial.println("NAT: ENABLED WHEN WAN IS CONNECTED");
  Serial.println("MAC FILTERING: READY");
  Serial.println("DNS FILTERING: READY");
  Serial.println("DASHBOARD: http://192.168.50.1");
  Serial.println("----------------------------------");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  server.handleClient();

  processDNS();

  if (millis() - lastClientCheck >= 1000) {
    lastClientCheck = millis();

    monitorClients();
  }

  if (millis() - lastWANCheck >= 15000) {
    checkWAN();
  }

  delay(1);
}
