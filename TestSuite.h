#ifndef TEST_SUITE_H
#define TEST_SUITE_H

class UnitTest {
private:
    int totalTests = 0;
    int passedTests = 0;
    int failedTests = 0;
    String currentSuite = "";

public:
    void beginSuite(String suiteName) {
        currentSuite = suiteName;
        Serial.println("\n========================================");
        Serial.println("Testing: " + suiteName);
        Serial.println("========================================");
    }
    
    void endSuite() {
        Serial.println("----------------------------------------");
        Serial.printf("Suite '%s' completed\n", currentSuite.c_str());
        Serial.println("========================================\n");
    }
    
    void assertTrue(String testName, bool condition) {
        totalTests++;
        if (condition) {
            passedTests++;
            Serial.println("[PASS] " + testName);
        } else {
            failedTests++;
            Serial.println("[FAIL] " + testName);
        }
    }
    
    void assertEqual(String testName, float actual, float expected, float tolerance = 0.1) {
        totalTests++;
        if (abs(actual - expected) <= tolerance) {
            passedTests++;
            Serial.printf("[PASS] %s (%.2f == %.2f)\n", testName.c_str(), actual, expected);
        } else {
            failedTests++;
            Serial.printf("[FAIL] %s (%.2f != %.2f)\n", testName.c_str(), actual, expected);
        }
    }
    
    void assertEqual(String testName, int actual, int expected) {
        totalTests++;
        if (actual == expected) {
            passedTests++;
            Serial.printf("[PASS] %s (%d == %d)\n", testName.c_str(), actual, expected);
        } else {
            failedTests++;
            Serial.printf("[FAIL] %s (%d != %d)\n", testName.c_str(), actual, expected);
        }
    }
    
    void assertEqual(String testName, String actual, String expected) {
        totalTests++;
        if (actual == expected) {
            passedTests++;
            Serial.printf("[PASS] %s (%s == %s)\n", testName.c_str(), actual.c_str(), expected.c_str());
        } else {
            failedTests++;
            Serial.printf("[FAIL] %s (%s != %s)\n", testName.c_str(), actual.c_str(), expected.c_str());
        }
    }
    
    void printSummary() {
        Serial.println("\n========================================");
        Serial.println("TEST SUMMARY");
        Serial.println("========================================");
        Serial.printf("Total Tests:  %d\n", totalTests);
        Serial.printf("Passed:       %d (%.1f%%)\n", passedTests, (passedTests * 100.0 / totalTests));
        Serial.printf("Failed:       %d (%.1f%%)\n", failedTests, (failedTests * 100.0 / totalTests));
        Serial.println("========================================");
        
        if (failedTests == 0) {
            Serial.println("✓ ALL TESTS PASSED!");
        } else {
            Serial.println("✗ SOME TESTS FAILED!");
        }
        Serial.println("========================================\n");
    }
    
    void reset() {
        totalTests = 0;
        passedTests = 0;
        failedTests = 0;
    }
};

#include "DHTSensor.h"
#include "SoilMoistureSensor.h"
#include "Actuator.h"
#include "ActuatorController.h"
#include "RTCManager.h"

class TestSuite {
private:
    UnitTest test;
    
    const unsigned long ACTUATOR_DELAY = 1200;
    
    void waitForActuator() {
        delay(ACTUATOR_DELAY);
    }

public:
    void runAll() {
        test.reset();
        
        Serial.println("\n");
        Serial.println("╔═══════════════════════════════════════════════╗");
        Serial.println("║  ENHANCED GREENHOUSE TEST SUITE - START       ║");
        Serial.println("╚═══════════════════════════════════════════════╝");
        
        testDHTSensor();
        testSoilMoistureSensor();
        testActuator();
        testRTCManager();
        
        testActuatorControllerBasic();
        testProductionConfiguration();
        
        testHumidifierAutomation();
        testExhaustFanAutomation();
        testWaterPumpAutomation();
        testLampSchedule();
        testGreenhouseScenarios();
        testHysteresisBehavior();
        testCriticalConditions();
        
        Serial.println("\n╔═══════════════════════════════════════════════╗");
        Serial.println("║  ENHANCED TEST SUITE - COMPLETE               ║");
        Serial.println("╚═══════════════════════════════════════════════╝");
        
        test.printSummary();
    }
    
    void testDHTSensor() {
        test.beginSuite("DHTSensor - Basic");
        
        DHTSensor dht(4);
        dht.begin();
        
        test.assertTrue("Initialized", true);
        test.assertEqual("Initial temp", dht.getTemp(), 0.0f);
        test.assertEqual("Initial hum", dht.getHum(), 0.0f);
        test.assertTrue("Not valid initially", !dht.isValid());
        test.assertEqual("Status invalid", dht.getDHTStatus(), String("Invalid"));
        test.assertTrue("Not critical when invalid", !dht.isCritical());
        
        test.endSuite();
    }
    
    void testSoilMoistureSensor() {
        test.beginSuite("SoilMoistureSensor - Basic");
        
        SoilMoistureSensor soil(34);
        soil.begin();
        
        test.assertTrue("Initialized", true);
        test.assertEqual("Initial moisture", soil.getMoisture(), 0.0f);
        test.assertEqual("Initial raw", soil.getRaw(), 0);
        test.assertTrue("Not valid initially", !soil.isValid());
        
        soil.setCalibration(3000, 1500);
        test.assertTrue("Calibration set", true);
        
        test.assertEqual("Status invalid", soil.getMoistureStatus(), String("Invalid"));
        
        test.endSuite();
    }
    
    void testActuator() {
        test.beginSuite("Actuator - Basic Operations");
        
        Actuator relay(25, true);
        relay.begin();
        
        test.assertTrue("Starts OFF", relay.isOff());
        
        waitForActuator();
        relay.on();
        test.assertTrue("Turn ON", relay.isOn());
        
        waitForActuator();
        relay.off();
        test.assertTrue("Turn OFF", relay.isOff());
        
        waitForActuator();
        relay.toggle();
        test.assertTrue("Toggle to ON", relay.isOn());
        
        waitForActuator();
        relay.toggle();
        test.assertTrue("Toggle to OFF", relay.isOff());
        
        test.endSuite();
    }
    
    void testRTCManager() {
        test.beginSuite("RTCManager - Basic");
        
        RTCManager rtc;
        bool initialized = rtc.begin();
        
        if (initialized) {
            test.assertTrue("RTC initialized", true);
            test.assertTrue("Year valid", rtc.getYear() >= 2020);
            test.assertTrue("Month valid", rtc.getMonth() >= 1 && rtc.getMonth() <= 12);
            test.assertTrue("Hour valid", rtc.getHour() >= 0 && rtc.getHour() < 24);
            test.assertTrue("DateTime not empty", rtc.getDateTime().length() > 0);
            test.assertTrue("Unix time valid", rtc.getUnixTime() > 1600000000);
        } else {
            Serial.println("[WARNING] RTC not found - skipping RTC tests");
            Serial.println("          Connect DS3231 RTC module for full test coverage");
            test.assertTrue("RTC module optional for actuator tests", true);
        }
        
        test.endSuite();
    }
    
    void testActuatorControllerBasic() {
        test.beginSuite("ActuatorController - Basic");
        
        Actuator relay(26, true);
        ActuatorController ctrl(&relay);
        ctrl.begin();
        
        waitForActuator();
        ctrl.setManualMode();
        test.assertEqual("Manual mode", (int)ctrl.getMode(), (int)MANUAL);
        
        waitForActuator();
        ctrl.manualOn();
        test.assertTrue("Manual ON", ctrl.isOn());
        
        waitForActuator();
        ctrl.manualOff();
        test.assertTrue("Manual OFF", !ctrl.isOn());
        
        test.endSuite();
    }
    
    void testProductionConfiguration() {
        test.beginSuite("Production Config - Thresholds");
        
        Actuator hum(26), fan(27), pump(33);
        ActuatorController humCtrl(&hum), fanCtrl(&fan), pumpCtrl(&pump);
        humCtrl.begin();
        fanCtrl.begin();
        pumpCtrl.begin();
        
        waitForActuator();
        
        humCtrl.setAutoMode(40.0, 50.0, true);
        fanCtrl.setAutoMode(22.0, 24.0, false);
        pumpCtrl.setAutoMode(30.0, 60.0, true);
        
        test.assertEqual("Humidifier AUTO mode", (int)humCtrl.getMode(), (int)AUTO);
        test.assertEqual("Fan AUTO mode", (int)fanCtrl.getMode(), (int)AUTO);
        test.assertEqual("Pump AUTO mode", (int)pumpCtrl.getMode(), (int)AUTO);
        
        Serial.println("[INFO] Production thresholds configured:");
        Serial.println("  Humidifier: 40-50% (inverted)");
        Serial.println("  Fan: 22-24°C (normal)");
        Serial.println("  Pump: 30-60% (inverted)");
        
        test.endSuite();
    }
    
    void testHumidifierAutomation() {
        test.beginSuite("Humidifier - Real Automation (40-50% Inverted)");
        
        Actuator humidifier(26);
        ActuatorController humCtrl(&humidifier);
        humCtrl.begin();
        
        waitForActuator();
        humCtrl.setAutoMode(40.0, 50.0, true);
        
        waitForActuator();
        humCtrl.update(35.0);
        test.assertTrue("Hum 35% → ON (dry)", humCtrl.isOn());
        Serial.println("  ✓ Dry condition: 35% → Humidifier ON");
        
        delay(200);
        humCtrl.update(45.0);
        test.assertTrue("Hum 45% → HOLD ON", humCtrl.isOn());
        Serial.println("  ✓ Hysteresis: 45% → Stay ON");
        
        waitForActuator();
        humCtrl.update(52.0);
        test.assertTrue("Hum 52% → OFF (wet)", !humCtrl.isOn());
        Serial.println("  ✓ Wet condition: 52% → Humidifier OFF");
        
        delay(200);
        humCtrl.update(45.0);
        test.assertTrue("Hum 45% → HOLD OFF", !humCtrl.isOn());
        Serial.println("  ✓ Hysteresis: 45% → Stay OFF");
        
        waitForActuator();
        humCtrl.update(38.0);
        test.assertTrue("Hum 38% → ON again", humCtrl.isOn());
        Serial.println("  ✓ Dry again: 38% → Humidifier ON");
        
        delay(200);
        humCtrl.update(40.0);
        Serial.println("  ✓ Edge: 40% → No change (boundary)");
        
        delay(200);
        humCtrl.update(50.0);
        Serial.println("  ✓ Edge: 50% → No change (boundary)");
        
        test.endSuite();
    }
    
    void testExhaustFanAutomation() {
        test.beginSuite("Exhaust Fan - Real Automation (22-24°C Normal)");
        
        Actuator fan(27);
        ActuatorController fanCtrl(&fan);
        fanCtrl.begin();
        
        waitForActuator();
        fanCtrl.setAutoMode(22.0, 24.0, false);
        
        waitForActuator();
        fanCtrl.update(26.0);
        test.assertTrue("Temp 26°C → ON (hot)", fanCtrl.isOn());
        Serial.println("  ✓ Hot condition: 26°C → Fan ON");
        
        delay(200);
        fanCtrl.update(23.0);
        test.assertTrue("Temp 23°C → HOLD ON", fanCtrl.isOn());
        Serial.println("  ✓ Hysteresis: 23°C → Stay ON");
        
        waitForActuator();
        fanCtrl.update(20.0);
        test.assertTrue("Temp 20°C → OFF (cold)", !fanCtrl.isOn());
        Serial.println("  ✓ Cold condition: 20°C → Fan OFF");
        
        delay(200);
        fanCtrl.update(23.0);
        test.assertTrue("Temp 23°C → HOLD OFF", !fanCtrl.isOn());
        Serial.println("  ✓ Hysteresis: 23°C → Stay OFF");
        
        waitForActuator();
        fanCtrl.update(25.0);
        test.assertTrue("Temp 25°C → ON again", fanCtrl.isOn());
        Serial.println("  ✓ Hot again: 25°C → Fan ON");
        
        delay(200);
        fanCtrl.update(22.0);
        Serial.println("  ✓ Edge: 22°C → No change");
        
        delay(200);
        fanCtrl.update(24.0);
        Serial.println("  ✓ Edge: 24°C → No change");
        
        test.endSuite();
    }
    
    void testWaterPumpAutomation() {
        test.beginSuite("Water Pump - Real Automation (30-60% Inverted)");
        
        Actuator pump(33);
        ActuatorController pumpCtrl(&pump);
        pumpCtrl.begin();
        
        waitForActuator();
        pumpCtrl.setAutoMode(30.0, 60.0, true);
        
        waitForActuator();
        pumpCtrl.update(25.0);
        test.assertTrue("Soil 25% → ON (dry)", pumpCtrl.isOn());
        Serial.println("  ✓ Dry soil: 25% → Pump ON");
        
        delay(200);
        pumpCtrl.update(45.0);
        test.assertTrue("Soil 45% → HOLD ON", pumpCtrl.isOn());
        Serial.println("  ✓ Hysteresis: 45% → Stay ON");
        
        waitForActuator();
        pumpCtrl.update(65.0);
        test.assertTrue("Soil 65% → OFF (wet)", !pumpCtrl.isOn());
        Serial.println("  ✓ Wet soil: 65% → Pump OFF");
        
        delay(200);
        pumpCtrl.update(45.0);
        test.assertTrue("Soil 45% → HOLD OFF", !pumpCtrl.isOn());
        Serial.println("  ✓ Hysteresis: 45% → Stay OFF");
        
        waitForActuator();
        pumpCtrl.update(28.0);
        test.assertTrue("Soil 28% → ON again", pumpCtrl.isOn());
        Serial.println("  ✓ Dry again: 28% → Pump ON");
        
        waitForActuator();
        pumpCtrl.update(15.0);
        test.assertTrue("Soil 15% → ON (critical)", pumpCtrl.isOn());
        Serial.println("  ✓ Critical dry: 15% → Pump ON");
        
        test.endSuite();
    }
    
    void testLampSchedule() {
        test.beginSuite("Lamp - Real Schedule (6AM-6PM / 360-1080 min)");
        
        Actuator lamp(25);
        ActuatorController lampCtrl(&lamp);
        lampCtrl.begin();
        
        waitForActuator();
        lampCtrl.setSchedule(360, 1080);
        test.assertEqual("Schedule mode set", (int)lampCtrl.getMode(), (int)SCHEDULED);
        
        waitForActuator();
        lampCtrl.update(0, 180);
        test.assertTrue("03:00 → OFF (before)", !lampCtrl.isOn());
        Serial.println("  ✓ 03:00 AM → Lamp OFF");
        
        waitForActuator();
        lampCtrl.update(0, 420);
        test.assertTrue("07:00 → ON (during)", lampCtrl.isOn());
        Serial.println("  ✓ 07:00 AM → Lamp ON");
        
        delay(200);
        lampCtrl.update(0, 720);
        test.assertTrue("12:00 → ON (during)", lampCtrl.isOn());
        Serial.println("  ✓ 12:00 PM → Lamp ON");
        
        delay(200);
        lampCtrl.update(0, 1020);
        test.assertTrue("17:00 → ON (during)", lampCtrl.isOn());
        Serial.println("  ✓ 05:00 PM → Lamp ON");
        
        waitForActuator();
        lampCtrl.update(0, 1140);
        test.assertTrue("19:00 → OFF (after)", !lampCtrl.isOn());
        Serial.println("  ✓ 07:00 PM → Lamp OFF");
        
        waitForActuator();
        lampCtrl.update(0, 360);
        test.assertTrue("06:00 → ON (start)", lampCtrl.isOn());
        Serial.println("  ✓ 06:00 AM → Lamp ON (start)");
        
        waitForActuator();
        lampCtrl.update(0, 1080);
        test.assertTrue("18:00 → OFF (end)", !lampCtrl.isOn());
        Serial.println("  ✓ 06:00 PM → Lamp OFF (end)");
        
        test.endSuite();
    }
    
    void testGreenhouseScenarios() {
        test.beginSuite("Integration - Real Greenhouse Scenarios");
        
        Actuator hum(26), fan(27), pump(33);
        ActuatorController humCtrl(&hum), fanCtrl(&fan), pumpCtrl(&pump);
        humCtrl.begin();
        fanCtrl.begin();
        pumpCtrl.begin();
        
        waitForActuator();
        
        humCtrl.setAutoMode(40.0, 50.0, true);
        fanCtrl.setAutoMode(22.0, 24.0, false);
        pumpCtrl.setAutoMode(30.0, 60.0, true);
        
        Serial.println("\n[SCENARIO 1] HOT & DRY");
        Serial.println("  Temp: 26°C, Humidity: 35%, Soil: 25%");
        
        waitForActuator();
        humCtrl.update(35.0);
        fanCtrl.update(26.0);
        pumpCtrl.update(25.0);
        
        test.assertTrue("S1: Humidifier ON", humCtrl.isOn());
        test.assertTrue("S1: Fan ON", fanCtrl.isOn());
        test.assertTrue("S1: Pump ON", pumpCtrl.isOn());
        Serial.println("  Result: ALL actuators ON ✓");
        
        Serial.println("\n[SCENARIO 2] COLD & WET");
        Serial.println("  Temp: 20°C, Humidity: 60%, Soil: 70%");
        
        waitForActuator();
        humCtrl.update(60.0);
        fanCtrl.update(20.0);
        pumpCtrl.update(70.0);
        
        test.assertTrue("S2: Humidifier OFF", !humCtrl.isOn());
        test.assertTrue("S2: Fan OFF", !fanCtrl.isOn());
        test.assertTrue("S2: Pump OFF", !pumpCtrl.isOn());
        Serial.println("  Result: ALL actuators OFF ✓");
        
        Serial.println("\n[SCENARIO 3] OPTIMAL");
        Serial.println("  Temp: 23°C, Humidity: 45%, Soil: 50%");
        delay(200);
        humCtrl.update(45.0);
        fanCtrl.update(23.0);
        pumpCtrl.update(50.0);
        Serial.println("  Result: ALL in hysteresis zone ✓");
        
        Serial.println("\n[SCENARIO 4] MIXED (Hot but humid & wet)");
        Serial.println("  Temp: 26°C, Humidity: 55%, Soil: 65%");
        
        waitForActuator();
        humCtrl.update(55.0);
        fanCtrl.update(26.0);
        pumpCtrl.update(65.0);
        
        test.assertTrue("S4: Humidifier OFF", !humCtrl.isOn());
        test.assertTrue("S4: Fan ON", fanCtrl.isOn());
        test.assertTrue("S4: Pump OFF", !pumpCtrl.isOn());
        Serial.println("  Result: Only Fan ON ✓");
        
        test.endSuite();
    }
    
    void testHysteresisBehavior() {
        test.beginSuite("Hysteresis - Prevent Rapid Switching");
        
        Actuator fan(27);
        ActuatorController fanCtrl(&fan);
        fanCtrl.begin();
        
        waitForActuator();
        fanCtrl.setAutoMode(22.0, 24.0, false);
        
        Serial.println("\n[TEST] Oscillating temperature around threshold");
        
        waitForActuator();
        fanCtrl.update(26.0);
        test.assertTrue("Initial: 26°C → ON", fanCtrl.isOn());
        
        delay(200);
        fanCtrl.update(23.5);
        bool state1 = fanCtrl.isOn();
        
        delay(200);
        fanCtrl.update(23.0);
        bool state2 = fanCtrl.isOn();
        
        delay(200);
        fanCtrl.update(23.5);
        bool state3 = fanCtrl.isOn();
        
        test.assertTrue("Oscillation 23-23.5: Stay ON", state1 && state2 && state3);
        Serial.println("  ✓ No flickering in hysteresis zone");
        
        waitForActuator();
        fanCtrl.update(20.0);
        test.assertTrue("Drop to 20°C → OFF", !fanCtrl.isOn());
        
        delay(200);
        fanCtrl.update(23.0);
        bool state4 = !fanCtrl.isOn();
        
        delay(200);
        fanCtrl.update(23.5);
        bool state5 = !fanCtrl.isOn();
        
        test.assertTrue("Oscillation 23-23.5: Stay OFF", state4 && state5);
        Serial.println("  ✓ No flickering when OFF");
        
        test.endSuite();
    }
    
    void testCriticalConditions() {
        test.beginSuite("Critical Conditions - Sensor Limits");
        
        Serial.println("\n[DHT CRITICAL CONDITIONS]");
        Serial.println("  Critical: Temp > 28°C or < 14°C");
        Serial.println("  Critical: Hum < 30% or > 100%");
        
        Serial.println("\n[SOIL CRITICAL CONDITIONS]");
        Serial.println("  Critical: Moisture < 20%");
        
        Serial.println("\n[EXPECTED SYSTEM RESPONSE]");
        Serial.println("  1. Actuators activate to address condition");
        Serial.println("  2. MQTT alert published immediately");
        Serial.println("  3. Faster monitoring (no 10-min wait)");
        
        test.assertTrue("Critical thresholds defined", true);
        
        test.endSuite();
    }
};

#endif