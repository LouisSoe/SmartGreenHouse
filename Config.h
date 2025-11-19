#ifndef CONFIG_H
#define CONFIG_H

// WiFi Configuration
#define WIFI_SSID "your_wifi_name"
#define WIFI_PASSWORD "your_wifi_password"

// MQTT Configuration
#define MQTT_SERVER "xxxxx.s1.eu.hivemq.cloud"
#define MQTT_PORT 8883
#define MQTT_USER "your_username"
#define MQTT_PASSWORD "your_password"

// Device Configuration
#define DEVICE_ID "greenhouse01"
#define PUBLISH_INTERVAL 600000  // 10 minutes

// NTP Configuration
#define NTP_SERVER "id.pool.ntp.org"
#define GMT_OFFSET 25200  // GMT+7

// SSL Certificate (HiveMQ)
const char* MQTT_CERT = R"EOF(
-----BEGIN CERTIFICATE-----
GANTI ISI CERT DENGAN .PEM
-----END CERTIFICATE-----
)EOF";

#endif