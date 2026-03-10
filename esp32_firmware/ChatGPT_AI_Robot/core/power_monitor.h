/*
 * POWER_MONITOR.H
 * Battery Voltage Monitoring and Power Management
 * 
 * This file monitors the 18650 battery voltage to protect the battery
 * from over-discharge and provide low battery warnings.
 * 
 * VOLTAGE RANGES (18650 Li-ion):
 * - 4.2V = Fully charged
 * - 3.7V = Nominal voltage
 * - 3.3V = Low battery warning
 * - 3.0V = Critical - shutdown to protect battery
 * 
 * HOW IT WORKS:
 * - Reads voltage via ADC with voltage divider
 * - Converts ADC reading to actual voltage
 * - Calculates battery percentage
 * - Triggers warnings and safety actions
 */

#ifndef POWER_MONITOR_H
#define POWER_MONITOR_H

#include <Arduino.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// POWER MONITOR CLASS
// ============================================================================

class PowerMonitor {
private:
    float currentVoltage;
    float minVoltage;
    float maxVoltage;
    int batteryPercentage;
    bool lowBatteryWarning;
    bool criticalBattery;
    
    // Voltage smoothing (running average)
    static const int SAMPLE_COUNT = 10;
    float voltageSamples[SAMPLE_COUNT];
    int sampleIndex;
    
    // Calibration offset (adjust if readings are inaccurate)
    float calibrationOffset;

public:
    // Constructor
    PowerMonitor() {
        currentVoltage = 0.0;
        minVoltage = 4.2;
        maxVoltage = 0.0;
        batteryPercentage = 100;
        lowBatteryWarning = false;
        criticalBattery = false;
        sampleIndex = 0;
        calibrationOffset = 0.0; // Adjust this if readings are off
        
        // Initialize sample array
        for(int i = 0; i < SAMPLE_COUNT; i++) {
            voltageSamples[i] = 3.7; // Start at nominal voltage
        }
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin() {
        // Configure ADC pin
        pinMode(BATTERY_ADC_PIN, INPUT);
        
        // ESP32-S3 ADC configuration
        analogReadResolution(12); // 12-bit ADC (0-4095)
        analogSetAttenuation(ADC_11db); // Full range 0-3.3V
        
        // Take initial reading
        update();
        
        Serial.println("[POWER] Battery monitor initialized");
        Serial.print("  Initial voltage: ");
        Serial.print(currentVoltage, 2);
        Serial.println("V");
    }

    // ========================================================================
    // VOLTAGE READING & CALCULATION
    // ========================================================================

    // Read battery voltage
    float readVoltage() {
        // Read ADC value (0-4095)
        int adcValue = analogRead(BATTERY_ADC_PIN);
        
        // Convert ADC to voltage (with voltage divider)
        // Formula: V_battery = (ADC / 4095) * 3.3V * (R1+R2)/R2
        float adcVoltage = (adcValue / 4095.0) * ADC_REFERENCE_VOLTAGE;
        
        // Calculate actual battery voltage using voltage divider ratio
        float ratio = (VOLTAGE_DIVIDER_R1 + VOLTAGE_DIVIDER_R2) / VOLTAGE_DIVIDER_R2;
        float voltage = adcVoltage * ratio * BATTERY_CALIBRATION;
        
        // Apply calibration offset
        voltage += calibrationOffset;
        
        // Add to rolling average
        voltageSamples[sampleIndex] = voltage;
        sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;
        
        // Calculate average
        float sum = 0;
        for(int i = 0; i < SAMPLE_COUNT; i++) {
            sum += voltageSamples[i];
        }
        return sum / SAMPLE_COUNT;
    }

    // Update voltage reading and status
    void update() {
        currentVoltage = readVoltage();
        
        // Track min/max
        if(currentVoltage < minVoltage) minVoltage = currentVoltage;
        if(currentVoltage > maxVoltage) maxVoltage = currentVoltage;
        
        // Calculate percentage (3.0V = 0%, 4.2V = 100%)
        batteryPercentage = map(currentVoltage * 100, 
                                BATTERY_MIN_VOLTAGE * 100,
                                BATTERY_FULL_VOLTAGE * 100,
                                0, 100);
        batteryPercentage = constrain(batteryPercentage, 0, 100);
        
        // Check warning levels
        lowBatteryWarning = (currentVoltage <= BATTERY_LOW_VOLTAGE);
        criticalBattery = (currentVoltage <= BATTERY_MIN_VOLTAGE);
        
        // Log warnings
        if(criticalBattery) {
            Serial.println("[POWER] ⚠️ CRITICAL BATTERY! Shutdown recommended!");
        } else if(lowBatteryWarning) {
            Serial.println("[POWER] ⚠️ Low battery warning");
        }
    }

    // ========================================================================
    // STATUS GETTERS
    // ========================================================================

    float getVoltage() { return currentVoltage; }
    int getPercentage() { return batteryPercentage; }
    bool isLowBattery() { return lowBatteryWarning; }
    bool isCriticalBattery() { return criticalBattery; }
    float getMinVoltage() { return minVoltage; }
    float getMaxVoltage() { return maxVoltage; }

    // ========================================================================
    // BATTERY STATUS CHECKS
    // ========================================================================

    bool isBatteryOK() {
        return !lowBatteryWarning && !criticalBattery;
    }

    bool shouldShutdown() {
        return criticalBattery;
    }

    bool canOperateMotors() {
        // Motors draw significant current - disable if battery is low
        return currentVoltage > (BATTERY_LOW_VOLTAGE + 0.1);
    }

    // Get battery status as string
    String getStatusString() {
        if(criticalBattery) return "CRITICAL";
        if(lowBatteryWarning) return "LOW";
        if(batteryPercentage > 80) return "GOOD";
        if(batteryPercentage > 50) return "FAIR";
        return "OK";
    }

    // Get battery icon for OLED display
    char getBatteryIcon() {
        if(criticalBattery) return '!';
        if(lowBatteryWarning) return '-';
        if(batteryPercentage > 75) return '█';
        if(batteryPercentage > 50) return '▓';
        if(batteryPercentage > 25) return '▒';
        return '░';
    }

    // ========================================================================
    // CALIBRATION
    // ========================================================================

    // Set calibration offset (compare with multimeter)
    void setCalibration(float offset) {
        calibrationOffset = offset;
        Serial.print("[POWER] Calibration offset set to: ");
        Serial.println(offset, 3);
    }

    // Auto-calibrate (call when battery is fully charged at 4.2V)
    void calibrateFullCharge() {
        float measuredVoltage = readVoltage();
        calibrationOffset = BATTERY_FULL_VOLTAGE - measuredVoltage;
        Serial.print("[POWER] Auto-calibrated. Offset: ");
        Serial.println(calibrationOffset, 3);
    }

    // ========================================================================
    // DIAGNOSTICS & DEBUGGING
    // ========================================================================

    void printStatus() {
        Serial.println("\n[POWER] Battery Status:");
        Serial.print("  Voltage: ");
        Serial.print(currentVoltage, 2);
        Serial.println("V");
        
        Serial.print("  Percentage: ");
        Serial.print(batteryPercentage);
        Serial.println("%");
        
        Serial.print("  Status: ");
        Serial.println(getStatusString());
        
        Serial.print("  Min/Max: ");
        Serial.print(minVoltage, 2);
        Serial.print("V / ");
        Serial.print(maxVoltage, 2);
        Serial.println("V");
        
        if(lowBatteryWarning) {
            Serial.println("  ⚠️ LOW BATTERY WARNING");
        }
        if(criticalBattery) {
            Serial.println("  🚨 CRITICAL - SHUTDOWN REQUIRED!");
        }
    }

    // Print detailed ADC info
    void printDiagnostics() {
        int adcValue = analogRead(BATTERY_ADC_PIN);
        float adcVoltage = (adcValue / 4095.0) * ADC_REFERENCE_VOLTAGE;
        
        Serial.println("\n[POWER] Diagnostics:");
        Serial.print("  ADC Raw: ");
        Serial.println(adcValue);
        
        Serial.print("  ADC Voltage: ");
        Serial.print(adcVoltage, 3);
        Serial.println("V");
        
        Serial.print("  Divider Ratio: ");
        float ratio = (VOLTAGE_DIVIDER_R1 + VOLTAGE_DIVIDER_R2) / VOLTAGE_DIVIDER_R2;
        Serial.println(ratio, 2);
        
        Serial.print("  Calculated Battery: ");
        Serial.print(currentVoltage, 3);
        Serial.println("V");
        
        Serial.print("  Calibration Offset: ");
        Serial.print(calibrationOffset, 3);
        Serial.println("V");
    }

    // Reset min/max tracking
    void resetMinMax() {
        minVoltage = currentVoltage;
        maxVoltage = currentVoltage;
        Serial.println("[POWER] Min/Max reset");
    }

    // ========================================================================
    // POWER MANAGEMENT ACTIONS
    // ========================================================================

    // Reduce power consumption
    void enterLowPowerMode() {
        Serial.println("[POWER] Entering low power mode");
        // Reduce CPU frequency
        setCpuFrequencyMhz(80); // Reduce from 240MHz to 80MHz
        
        // Disable WiFi if enabled
        // (WiFi manager will handle this)
    }

    // Restore normal power mode
    void exitLowPowerMode() {
        Serial.println("[POWER] Exiting low power mode");
        setCpuFrequencyMhz(240); // Restore to 240MHz
    }

    // Emergency shutdown sequence
    void emergencyShutdown() {
        Serial.println("[POWER] 🚨 EMERGENCY SHUTDOWN!");
        Serial.println("Battery critically low - protecting battery");
        
        // Stop all motors
        // Display warning on OLED
        // Save any important data
        // Enter deep sleep
        
        delay(2000); // Give time for user to see message
        
        // Deep sleep indefinitely (press reset to wake)
        esp_deep_sleep_start();
    }
};

#endif // POWER_MONITOR_H