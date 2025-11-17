#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include "DHTSensor.h"
#include "SoilMoistureSensor.h"
#include "RTCManager.h"
#include "Actuator.h"
#include "ActuatorController.h"
#include "MQTTPublisher.h"
#include "TestSuite.h"  

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// MQTT credentials
const char* mqtt_server = "broker.example.com";
const int mqtt_port = 1883;
const char* mqtt_user = "your_user";
const char* mqtt_pass = "your_pass";

TestSuite testSuite;
#define TEST_MODE true

// Pin definitions
#define DHT_PIN 4
#define SOIL_PIN 34
#define LAMP_PIN 25
#define HUMIDIFIER_PIN 26
#define EXHAUST_FAN_PIN 27
#define WATER_PUMP_PIN 33

// Objects
WiFiClient espClient;
PubSubClient mqttClient(espClient);
RTCManager rtc;

DHTSensor dht(DHT_PIN);
SoilMoistureSensor soil(SOIL_PIN);

Actuator lamp(LAMP_PIN);
Actuator humidifier(HUMIDIFIER_PIN);
Actuator exhaustFan(EXHAUST_FAN_PIN);
Actuator waterPump(WATER_PUMP_PIN);

ActuatorController lampCtrl(&lamp);
ActuatorController humidifierCtrl(&humidifier);
ActuatorController fanCtrl(&exhaustFan);
ActuatorController pumpCtrl(&waterPump);

MQTTPublisher publisher(&mqttClient, &rtc, "greenhouse01");

// Track critical state
bool wasCritical = false;

void setup() {
    Serial.begin(115200);
    delay(2000);
    
    Serial.println("\n\n");
    Serial.println("╔════════════════════════════════════════╗");
    Serial.println("║   Greenhouse Monitoring System         ║");
    Serial.println("╚════════════════════════════════════════╝");
    
    if (TEST_MODE) {
        Serial.println("\n>>> RUNNING IN TEST MODE <<<\n");
        delay(1000);
        
        // Run all unit tests
        testSuite.runAll();
        
        Serial.println("\n>>> TEST MODE COMPLETED <<<");
        Serial.println(">>> Change TEST_MODE to false for production <<<\n");
        Serial.println(">>> System will halt in test mode <<<\n");
        
    } else {
        Serial.println("\n>>> RUNNING IN PRODUCTION MODE <<<\n");
        
        // Connect WiFi
        Serial.print("[INFO] Connecting to WiFi");
        WiFi.begin(ssid, password);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\n[OK] WiFi connected");
        Serial.print("[INFO] IP Address: ");
        Serial.println(WiFi.localIP());
        
        // Setup MQTT
        mqttClient.setServer(mqtt_server, mqtt_port);
        mqttClient.setCallback(mqttCallback);
        Serial.println("[OK] MQTT configured");
        
        // Initialize RTC
        if (!rtc.begin()) {
            Serial.println("[ERROR] RTC initialization failed!");
            while(1) delay(1000);
        }
        Serial.println("[OK] RTC initialized");
        Serial.println("[INFO] Current time: " + rtc.getDateTime());
        
        // Initialize sensors
        dht.begin();
        Serial.println("[OK] DHT sensor initialized");
        
        soil.begin();
        Serial.println("[OK] Soil moisture sensor initialized");
        
        // Initialize actuators
        lampCtrl.begin();
        humidifierCtrl.begin();
        fanCtrl.begin();
        pumpCtrl.begin();
        Serial.println("[OK] Actuators initialized");
        
        // Setup automation
        lampCtrl.setSchedule(360, 1080); // 6AM - 6PM
        humidifierCtrl.setAutoMode(40.0, 50.0, true);
        fanCtrl.setAutoMode(22.0, 24.0, false);
        pumpCtrl.setAutoMode(30.0, 60.0, true);
        Serial.println("[OK] Automation configured");
        Serial.println("    - Lamp: Scheduled 06:00-18:00");
        Serial.println("    - Humidifier: Auto (40-50%)");
        Serial.println("    - Exhaust Fan: Auto (22-24°C)");
        Serial.println("    - Water Pump: Auto (30-60%)");
        
        // Optional: Set custom publish interval
        // publisher.setInterval(300000); // 5 minutes
        Serial.println("[OK] MQTT publish interval: 10 minutes");
        
        Serial.println("\n>>> SYSTEM READY <<<\n");
    }
}


void loop() {
    if (TEST_MODE) {
        // Do nothing in test mode, just halt
        delay(10000);
        return;
    }

    // Reconnect MQTT if needed
    if (!mqttClient.connected()) {
        reconnectMQTT();
    }
    mqttClient.loop();
    
    // Update sensors
    dht.update();
    soil.update();
    
    // Check critical state
    bool isCritical = dht.isCritical() || soil.isCritical();
    
    // Send alert when entering critical state
    // Send alert when entering critical state
    if (isCritical && !wasCritical) {
        Serial.println("\n[ALERT] Critical condition detected!");
        
        // Call publishAlert with both sensor objects, not strings
        publisher.publishAlert(dht, soil);
        
        if (dht.isCritical()) {
            String msg = "Temperature: " + String(dht.getTemp(), 1) + "°C, Humidity: " + String(dht.getHum(), 1) + "%";
            Serial.println("[ALERT] DHT - " + msg);
        }
        if (soil.isCritical()) {
            String msg = "Soil moisture critically low: " + String(soil.getMoisture(), 1) + "%";
            Serial.println("[ALERT] SOIL - " + msg);
        }
        wasCritical = true;
    } else if (!isCritical && wasCritical) {
        Serial.println("[INFO] Critical condition cleared");
        wasCritical = false;
    }
    // Publish sensor data (auto-handles timing and critical conditions)
    publisher.publish(dht, soil);
    
    // Update actuators
    uint16_t currentMinutes = rtc.getMinutesFromMidnight();
    lampCtrl.update(0, currentMinutes);
    humidifierCtrl.update(dht.getHum(), currentMinutes);
    fanCtrl.update(dht.getTemp(), currentMinutes);
    pumpCtrl.update(soil.getMoisture(), currentMinutes);
    
    // Publish actuator status every 1 minute
    static unsigned long lastActuatorPublish = 0;
    if (millis() - lastActuatorPublish >= 60000) {
        publisher.publishActuators(lampCtrl, humidifierCtrl, fanCtrl, pumpCtrl);
        Serial.println("[MQTT] Actuator status published");
        lastActuatorPublish = millis();
    }

    
    delay(100);
}

void reconnectMQTT() {
    while (!mqttClient.connected()) {
        Serial.print("Connecting to MQTT...");
        
        String clientId = "ESP32-" + String(random(0xffff), HEX);
        
        if (mqttClient.connect(clientId.c_str(), mqtt_user, mqtt_pass)) {
            Serial.println("connected");
            
            // Subscribe to control topics
            mqttClient.subscribe("greenhouse/greenhouse01/control/#");
            
        } else {
            Serial.print("failed, rc=");
            Serial.print(mqttClient.state());
            Serial.println(" retrying in 5s");
            delay(5000);
        }
    }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    String message;
    for (int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    
    Serial.println("Message: " + String(topic) + " - " + message);
    
    // Handle control commands
    String topicStr = String(topic);
    
    if (topicStr.endsWith("/lamp")) {
        lampCtrl.setManualMode();
        if (message == "ON") lampCtrl.manualOn();
        else if (message == "OFF") lampCtrl.manualOff();
    }
    else if (topicStr.endsWith("/humidifier")) {
        humidifierCtrl.setManualMode();
        if (message == "ON") humidifierCtrl.manualOn();
        else if (message == "OFF") humidifierCtrl.manualOff();
    }
    else if (topicStr.endsWith("/fan")) {
        fanCtrl.setManualMode();
        if (message == "ON") fanCtrl.manualOn();
        else if (message == "OFF") fanCtrl.manualOff();
    }
    else if (topicStr.endsWith("/pump")) {
        pumpCtrl.setManualMode();
        if (message == "ON") pumpCtrl.manualOn();
        else if (message == "OFF") pumpCtrl.manualOff();
    }
    else if (topicStr.endsWith("/force_publish")) {
        publisher.forceSend();
    }
}