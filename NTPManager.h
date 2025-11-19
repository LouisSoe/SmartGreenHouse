#ifndef NTP_MANAGER_H
#define NTP_MANAGER_H

#include <time.h>

class NTPManager {
private:
    bool initialized = false;
    const char* ntpServer = "pool.ntp.org";
    const long gmtOffset_sec = 25200;  // GMT+7 (Indonesia WIB) = 7*3600
    const int daylightOffset_sec = 0;
    
    time_t now;
    struct tm timeinfo;

public:
    bool begin() {
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        delay(2000);
        
        if (!getLocalTime(&timeinfo)) {
            initialized = false;
            return false;
        }
        
        initialized = true;
        return true;
    }
    
    void update() {
        if (!initialized) return;
        time(&now);
        localtime_r(&now, &timeinfo);
    }
    
    uint16_t getYear() const { return timeinfo.tm_year + 1900; }
    uint8_t getMonth() const { return timeinfo.tm_mon + 1; }
    uint8_t getDay() const { return timeinfo.tm_mday; }
    uint8_t getHour() const { return timeinfo.tm_hour; }
    uint8_t getMinute() const { return timeinfo.tm_min; }
    uint8_t getSecond() const { return timeinfo.tm_sec; }
    
    uint16_t getMinutesFromMidnight() const {
        return timeinfo.tm_hour * 60 + timeinfo.tm_min;
    }
    
    String getDateTime() const {
        char buffer[20];
        sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
                getYear(), getMonth(), getDay(),
                getHour(), getMinute(), getSecond());
        return String(buffer);
    }
    
    String getTime() const {
        char buffer[9];
        sprintf(buffer, "%02d:%02d:%02d", getHour(), getMinute(), getSecond());
        return String(buffer);
    }
    
    uint32_t getUnixTime() const {
        return (uint32_t)now;
    }
    
    float getTemperature() { 
        return 0.0;  // NTP tidak punya temperature sensor
    }
    
    bool isInitialized() const { return initialized; }
};

#endif