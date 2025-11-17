#ifndef SOIL_MOISTURE_SENSOR_H
#define SOIL_MOISTURE_SENSOR_H

class SoilMoistureSensor {
private:
    uint8_t pin;
    int rawValue = 0;
    float percentage = 0.0;
    unsigned long lastReadTime = 0;
    const unsigned long readInterval = 5000;
    
    int airValue = 3200;
    int waterValue = 1300;
    
    static constexpr float DRY_THRESHOLD = 30.0;
    static constexpr float WET_THRESHOLD = 70.0;
    
    bool validReading = false;
    uint8_t failures = 0;

public:
    SoilMoistureSensor(uint8_t analogPin) : pin(analogPin) {}
    
    void begin() {
        pinMode(pin, INPUT);
        validReading = false;
        failures = 0;
    }
    
    void setCalibration(int dry, int wet) {
        airValue = dry;
        waterValue = wet;
    }
    
    void calibrate() {
        Serial.println("Place in AIR, wait 3s...");
        delay(3000);
        long sum = 0;
        for (int i = 0; i < 50; i++) {
            sum += analogRead(pin);
            delay(100);
        }
        airValue = sum / 50;
        Serial.printf("Air: %d\n", airValue);
        
        Serial.println("Place in WATER, wait 5s...");
        delay(5000);
        sum = 0;
        for (int i = 0; i < 50; i++) {
            sum += analogRead(pin);
            delay(100);
        }
        waterValue = sum / 50;
        Serial.printf("Water: %d\n", waterValue);
    }
    
    void update() {
        if (millis() - lastReadTime < readInterval) return;
        
        int val = analogRead(pin);
        
        if (val >= 0 && val <= 4095) {
            float pct = map(val, airValue, waterValue, 0, 100);
            pct = constrain(pct, 0, 100);
            
            rawValue = val;
            percentage = pct;
            validReading = true;
            failures = 0;
        } else {
            if (++failures >= 3) validReading = false;
        }
        
        lastReadTime = millis();
    }
    
    int getRaw() const { return rawValue; }
    float getMoisture() const { return percentage; }
    bool isValid() const { return validReading; }
    
    bool isDry() const { return validReading && percentage < DRY_THRESHOLD; }
    bool isWet() const { return validReading && percentage > WET_THRESHOLD; }
    bool isCritical() const { return validReading && percentage < DRY_THRESHOLD - 10; }
    String getMoistureStatus() const {
        if (!validReading) return "Invalid";
        if (isCritical()) return "Critical";
        if (isDry()) return "Dry";
        if (isWet()) return "Wet";
        return "Optimal";
    }
};

#endif