#ifndef MQTT_PUBLISHER_H
#define MQTT_PUBLISHER_H

#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "DHTSensor.h"
#include "SoilMoistureSensor.h"
#include "RTCManager.h"
#include "ActuatorController.h"

class MQTTPublisher {
private:
    PubSubClient* mqtt;
    RTCManager* rtc;
    
    unsigned long lastPublish = 0;
    unsigned long publishInterval = 600000; // 10 min
    
    String baseTopic;
    String deviceId;
    bool forcePublish = false;
    bool lastCriticalState = false;

public:
    MQTTPublisher(PubSubClient* client, RTCManager* rtcMgr, const char* device = "greenhouse01") 
        : mqtt(client), rtc(rtcMgr), deviceId(device) {
        baseTopic = "greenhouse/" + deviceId;
    }
    
    void setInterval(unsigned long ms) { publishInterval = ms; }
    void forceSend() { forcePublish = true; }
    
    bool publish(DHTSensor& dht, SoilMoistureSensor& soil) {
        bool isCritical = dht.isCritical() || soil.isCritical();
        unsigned long now = millis();
        
        // Publish if: forced, critical, or interval reached
        if (!forcePublish && !isCritical && (now - lastPublish < publishInterval)) {
            return false;
        }
        
        if (!mqtt->connected()) return false;
        
        // Update RTC cache
        rtc->update();
        
        StaticJsonDocument<384> doc;
        
        doc["timestamp"] = rtc->getDateTime();
        doc["device_id"] = deviceId;
        doc["unix_time"] = rtc->getUnixTime();
        
        JsonObject d = doc.createNestedObject("dht");
        d["temperature"] = round(dht.getTemp() * 10) / 10.0;
        d["humidity"] = round(dht.getHum() * 10) / 10.0;
        d["status"] = dht.getDHTStatus();
        d["valid"] = dht.isValid();
        d["critical"] = dht.isCritical();
        
        JsonObject s = doc.createNestedObject("soil");
        s["moisture"] = round(soil.getMoisture() * 10) / 10.0;
        s["raw_value"] = soil.getRaw();
        s["status"] = soil.getMoistureStatus();
        s["valid"] = soil.isValid();
        s["critical"] = soil.isCritical();
        
        doc["critical_alert"] = isCritical;
        doc["rtc_temp"] = round(rtc->getTemperature() * 10) / 10.0;
        
        char buffer[384];
        serializeJson(doc, buffer);
        
        String topic = baseTopic + "/sensors";
        bool success = mqtt->publish(topic.c_str(), buffer);
        
        if (success) {
            lastPublish = now;
            forcePublish = false;
            
            // Send alert on critical state change
            if (isCritical && !lastCriticalState) {
                publishAlert(dht, soil);
            }
            lastCriticalState = isCritical;
        }
        
        return success;
    }
    
    void publishActuators(ActuatorController& lamp, ActuatorController& hum, 
                         ActuatorController& fan, ActuatorController& pump) {
        if (!mqtt->connected()) return;
        
        StaticJsonDocument<128> doc;
        doc["timestamp"] = rtc->getDateTime();
        doc["lamp"] = lamp.isOn();
        doc["humidifier"] = hum.isOn();
        doc["exhaust_fan"] = fan.isOn();
        doc["water_pump"] = pump.isOn();
        
        char buffer[128];
        serializeJson(doc, buffer);
        
        mqtt->publish((baseTopic + "/actuators").c_str(), buffer);
    }
    
    void publishAlert(DHTSensor& dht, SoilMoistureSensor& soil) {
        if (!mqtt->connected()) return;
        
        StaticJsonDocument<192> doc;
        doc["timestamp"] = rtc->getDateTime();
        doc["device_id"] = deviceId;
        doc["severity"] = "critical";
        
        String msg = "";
        if (dht.isCritical()) {
            msg += "DHT: Temp=" + String(dht.getTemp(), 1) + "C Hum=" + String(dht.getHum(), 1) + "% ";
        }
        if (soil.isCritical()) {
            msg += "Soil: " + String(soil.getMoisture(), 1) + "% ";
        }
        
        doc["message"] = msg;
        
        char buffer[192];
        serializeJson(doc, buffer);
        
        mqtt->publish((baseTopic + "/alerts").c_str(), buffer, true);
    }
};

#endif