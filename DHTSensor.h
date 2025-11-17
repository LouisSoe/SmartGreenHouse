#ifndef DHT_SENSOR_H
#define DHT_SENSOR_H

#include <DHT.h>

#define DHT_TYPE DHT11

class DHTSensor {
private:
    DHT dht;
    float temperature = 0.0;
    float humidity = 0.0;
    unsigned long lastReadTime = 0;
    const unsigned long readInterval = 2000;
    
    static constexpr float TEMP_MIN = 18.0;
    static constexpr float TEMP_MAX = 24.0;
    static constexpr float HUM_MIN = 40.0;
    static constexpr float HUM_MAX = 90.0;
    
    bool validReading = false;
    uint8_t failures = 0;

public:
    DHTSensor(uint8_t pin) : dht(pin, DHT_TYPE) {}

    void begin() {
        dht.begin();
        validReading = false;
        failures = 0;
    }

    void update() {
        if (millis() - lastReadTime < readInterval) return;
        
        float t = dht.readTemperature();
        float h = dht.readHumidity();
        
        if (!isnan(t) && !isnan(h) && t >= -40 && t <= 80 && h >= 0 && h <= 100) {
            temperature = t;
            humidity = h;
            validReading = true;
            failures = 0;
        } else {
            if (++failures >= 3) validReading = false;
        }
        
        lastReadTime = millis();
    }

    float getTemp() const { return temperature; }
    float getHum() const { return humidity; }
    bool isValid() const { return validReading; }
    
    bool isCritical() const {
        return validReading && (temperature > TEMP_MAX + 4 || temperature < TEMP_MIN - 4 || 
                                humidity < HUM_MIN - 10 || humidity > HUM_MAX + 10);
    }
    String getDHTStatus() const {
        if (!validReading) return "Invalid";
        if (isCritical()) return "Critical";
        return "Optimal";
    }
};

#endif
