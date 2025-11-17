#ifndef ACTUATOR_CONTROLLER_H
#define ACTUATOR_CONTROLLER_H

#include "Actuator.h"

enum ControlMode { MANUAL, AUTO, SCHEDULED };

class ActuatorController {
private:
    Actuator* actuator;
    ControlMode mode = MANUAL;
    
    unsigned long timerEnd = 0;
    
    uint16_t scheduleOn = 0;
    uint16_t scheduleOff = 0;
    
    float thresholdLow = 0.0;
    float thresholdHigh = 0.0;
    bool inverted = false;
    
public:
    ActuatorController(Actuator* act) : actuator(act) {}
    
    void begin() { actuator->begin(); }
    
    void setManualMode() { mode = MANUAL; timerEnd = 0; }
    
    void manualOn() { if (mode == MANUAL) actuator->on(); }
    void manualOff() { if (mode == MANUAL) actuator->off(); }
    
    void startTimer(unsigned long durationMs) {
        timerEnd = millis() + durationMs;
        actuator->on();
    }
    
    void setSchedule(uint16_t onMin, uint16_t offMin) {
        mode = SCHEDULED;
        scheduleOn = onMin;
        scheduleOff = offMin;
    }
    
    void setAutoMode(float low, float high, bool inv = false) {
        mode = AUTO;
        thresholdLow = low;
        thresholdHigh = high;
        inverted = inv;
    }
    
    void update(float sensorValue = 0.0, uint16_t currentMin = 0) {
        // Timer check
        if (timerEnd > 0) {
            if (millis() >= timerEnd) {
                timerEnd = 0;
                actuator->off();
            }
            return;
        }
        
        // Schedule
        if (mode == SCHEDULED) {
            actuator->set(currentMin >= scheduleOn && currentMin < scheduleOff);
            return;
        }
        
        // Auto
        if (mode == AUTO) {
            if (inverted) {
                if (sensorValue < thresholdLow) actuator->on();
                else if (sensorValue > thresholdHigh) actuator->off();
            } else {
                if (sensorValue > thresholdHigh) actuator->on();
                else if (sensorValue < thresholdLow) actuator->off();
            }
        }
    }
    
    bool isOn() const { return actuator->isOn(); }
    ControlMode getMode() const { return mode; }
    
    unsigned long getRemainingTime() const {
        if (timerEnd == 0 || millis() >= timerEnd) return 0;
        return timerEnd - millis();
    }
};

#endif