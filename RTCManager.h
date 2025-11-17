#ifndef RTC_MANAGER_H
#define RTC_MANAGER_H

#include <RTClib.h>

class RTCManager {
private:
    RTC_DS3231 rtc;
    bool initialized = false;
    DateTime currentTime;
    unsigned long lastUpdate = 0;
    const unsigned long updateInterval = 1000;

public:
    bool begin() {
        if (!rtc.begin()) {
            initialized = false;
            return false;
        }
        
        if (rtc.lostPower()) {
            rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        }
        
        initialized = true;
        currentTime = rtc.now();
        return true;
    }
    
    void update() {
        if (!initialized || millis() - lastUpdate < updateInterval) return;
        currentTime = rtc.now();
        lastUpdate = millis();
    }
    
    void setDateTime(uint16_t year, uint8_t month, uint8_t day, 
                     uint8_t hour, uint8_t minute, uint8_t second) {
        if (!initialized) return;
        rtc.adjust(DateTime(year, month, day, hour, minute, second));
        currentTime = rtc.now();
    }
    
    uint16_t getYear() const { return currentTime.year(); }
    uint8_t getMonth() const { return currentTime.month(); }
    uint8_t getDay() const { return currentTime.day(); }
    uint8_t getHour() const { return currentTime.hour(); }
    uint8_t getMinute() const { return currentTime.minute(); }
    uint8_t getSecond() const { return currentTime.second(); }
    
    uint16_t getMinutesFromMidnight() const {
        return currentTime.hour() * 60 + currentTime.minute();
    }
    
    String getDateTime() const {
        char buffer[20];
        sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d", 
                currentTime.year(), currentTime.month(), currentTime.day(),
                currentTime.hour(), currentTime.minute(), currentTime.second());
        return String(buffer);
    }
    
    String getTime() const {
        char buffer[9];
        sprintf(buffer, "%02d:%02d:%02d", currentTime.hour(), currentTime.minute(), currentTime.second());
        return String(buffer);
    }
    
    uint32_t getUnixTime() const { return currentTime.unixtime(); }
    
    float getTemperature() { 
        return initialized ? rtc.getTemperature() : 0.0; 
    }
    
    bool isInitialized() const { return initialized; }
};

#endif