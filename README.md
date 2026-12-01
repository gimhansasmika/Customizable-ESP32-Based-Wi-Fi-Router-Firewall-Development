# Customizable ESP32-Based Wi-Fi Router

An educational wireless router prototype built using the **ESP32-WROOM-32U** and **Arduino IDE**, exploring wireless networking, router architecture, and basic network security.

## Network Architecture

```text
Internet
   |
Dialog Huawei B310s-925 Router
   |
   | Wi-Fi WAN (STA Mode)
   |
ESP32-WROOM-32U
   |
   | Wi-Fi LAN (AP Mode)
   |
Smartphones / Laptops / Wireless Clients
```

## Key Features

- **Wireless Networking:** Simultaneous Wi-Fi Station (STA) and Access Point (AP) modes.
- **WAN/LAN Configuration:** Separate wireless WAN and LAN networks.
- **DHCP Management:** Automatic IP address allocation and client monitoring.
- **NAT/NAPT:** Internet sharing between WAN and LAN clients.
- **Web Management Dashboard:** Real-time router status monitoring.
- **MAC Filtering:** Device blocking and unblocking.
- **DNS Filtering:** Domain-based access restriction.
- **Firewall Concepts:** Basic access control and activity logging.
- **WAN Monitoring:** Connection status, RSSI monitoring, and automatic reconnection.

## Technologies Used

- ESP32-WROOM-32U
- Arduino IDE
- C/C++
- Wi-Fi STA/AP
- IPv4 Addressing and Subnetting
- DHCP
- NAT/NAPT
- DNS
- HTML, CSS and HTTP

## Network Configuration

| Parameter | Configuration |
|---|---|
| LAN SSID | ESP32-EDU-ROUTER |
| LAN Gateway | 192.168.50.1 |
| Subnet Mask | 255.255.255.0 |
| DHCP Starting IP | 192.168.50.2 |
| Maximum Clients | 4 |
| Dashboard | http://192.168.50.1 |

## Setup Instructions

1. Install Arduino IDE and the ESP32 board package (Core 3.3.4).
2. Select **ESP32 Dev Module**.
3. Configure your upstream Wi-Fi credentials in the code:

```cpp
const char* WAN_SSID = "YOUR_WIFI_NAME";
const char* WAN_PASSWORD = "YOUR_WIFI_PASSWORD";
```

4. Connect the external antenna to the ESP32-WROOM-32U.
5. Upload the sketch to the ESP32.
6. Open Serial Monitor at **115200 baud**.
7. Connect a phone or laptop to the ESP32 Wi-Fi network.
8. Open **http://192.168.50.1** to access the dashboard.

## Important Limitations

This is an educational router prototype, not an enterprise-grade router or firewall.

- MAC filtering controls wireless client access.
- DNS filtering works when clients use the ESP32 DNS service and can be bypassed by alternative DNS methods.
- General packet-level IP filtering and TCP/UDP port filtering are not implemented.
- The example dashboard does not include authentication.
- The ESP32 shares one 2.4 GHz radio between STA and AP modes, limiting performance.

## Learning Outcomes

- Wireless router architecture and STA/AP operation
- WAN/LAN networking
- DHCP and NAT/NAPT implementation
- Wireless client management
- DNS-based filtering and access control
- Web-based network monitoring
- Embedded networking and troubleshooting

## Future Improvements

- Authenticated web dashboard
- Persistent firewall configuration
- Advanced packet-level firewall using ESP-IDF/lwIP
- Improved network monitoring and security

---

**Project Type:** Educational Networking and Embedded Systems Project
