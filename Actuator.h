#ifndef ACTUATOR_H
#define ACTUATOR_H

class Actuator {
private:
    uint8_t pin;
    bool state = false;
    bool inverted = false;
    unsigned long lastToggleTime = 0;
    const unsigned long minToggleInterval = 1000;
    
public:
    Actuator() : pin(0) {}
    Actuator(uint8_t relayPin, bool activeHigh = true) : pin(relayPin), inverted(!activeHigh) {}
    
    void begin() {
        pinMode(pin, OUTPUT);
        off();
    }
    
    void on() {
        if (millis() - lastToggleTime < minToggleInterval) return;
        state = true;
        digitalWrite(pin, inverted ? LOW : HIGH);
        lastToggleTime = millis();
    }
    
    void off() {
        if (millis() - lastToggleTime < minToggleInterval) return;
        state = false;
        digitalWrite(pin, inverted ? HIGH : LOW);
        lastToggleTime = millis();
    }
    
    void toggle() {
        if (state) off();
        else on();
    }
    
    void set(bool value) {
        if (value) on();
        else off();
    }
    
    bool isOn() const { return state; }
    bool isOff() const { return !state; }
};

#endif