/*
 * KY038.H
 * KY-038 Sound Sensor Module
 * 
 * Detects sound/claps for wake word activation.
 * 
 * FEATURES:
 * - Digital output (HIGH when sound detected)
 * - Clap detection
 * - Double-clap wake pattern
 * - Debouncing
 * - Adjustable sensitivity (via onboard potentiometer)
 * 
 * WAKE PATTERN:
 * - User claps twice quickly
 * - Robot activates and starts listening
 * - Prevents accidental activation from ambient noise
 */

#ifndef KY038_H
#define KY038_H

#include <Arduino.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// SOUND SENSOR CLASS
// ============================================================================

class SoundSensor {
private:
    uint8_t digitalPin;
    bool isInitialized;
    
    // Clap detection
    int clapCount;
    unsigned long lastClapTime;
    unsigned long firstClapTime;
    bool wakeWordDetected;
    
    // Debouncing
    unsigned long lastTriggerTime;
    bool lastState;

public:
    // Constructor
    SoundSensor() {
        digitalPin = SOUND_SENSOR_PIN;
        isInitialized = false;
        clapCount = 0;
        lastClapTime = 0;
        firstClapTime = 0;
        wakeWordDetected = false;
        lastTriggerTime = 0;
        lastState = LOW;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin() {
        pinMode(digitalPin, INPUT);
        
        Serial.println("[SOUND] Initializing KY-038 sound sensor...");
        Serial.printf("  Pin: GPIO %d\n", digitalPin);
        Serial.printf("  Wake pattern: %d claps within %d ms\n", 
                     WAKE_PATTERN_CLAPS, CLAP_TIMEOUT_MS);
        
        // Test sensor
        delay(100);
        bool state = digitalRead(digitalPin);
        Serial.printf("  Initial state: %s\n", state ? "HIGH" : "LOW");
        
        isInitialized = true;
        Serial.println("[SOUND] ✓ Sound sensor ready");
    }

    // ========================================================================
    // SOUND DETECTION
    // ========================================================================

    // Check if sound is currently detected
    bool isSoundDetected() {
        if(!isInitialized) return false;
        
        bool currentState = digitalRead(digitalPin);
        
        // Invert logic if sensor is active-low
        if(!SOUND_ACTIVE_HIGH) {
            currentState = !currentState;
        }
        
        return currentState == HIGH;
    }

    // Read sensor with debouncing
    bool readWithDebounce() {
        bool currentState = isSoundDetected();
        unsigned long currentTime = millis();
        
        // Only register state change if enough time has passed
        if(currentState != lastState) {
            if(currentTime - lastTriggerTime >= SOUND_DEBOUNCE_MS) {
                lastState = currentState;
                lastTriggerTime = currentTime;
                return currentState;
            }
        }
        
        return false;
    }

    // ========================================================================
    // CLAP DETECTION
    // ========================================================================

    void update() {
        if(!isInitialized || !ENABLE_WAKE_WORD) return;
        
        unsigned long currentTime = millis();
        
        // Check for clap timeout
        if(clapCount > 0 && (currentTime - lastClapTime > CLAP_TIMEOUT_MS)) {
            // Timeout - reset clap counter
            #if DEBUG_SENSORS
            if(clapCount > 0) {
                Serial.printf("[SOUND] Clap timeout (had %d claps)\n", clapCount);
            }
            #endif
            clapCount = 0;
            firstClapTime = 0;
        }
        
        // Detect new clap
        if(readWithDebounce() && isSoundDetected()) {
            registerClap();
        }
        
        // Reset wake word flag after cooldown
        if(wakeWordDetected && (currentTime - lastClapTime > CLAP_COOLDOWN_MS)) {
            wakeWordDetected = false;
        }
    }

    void registerClap() {
        unsigned long currentTime = millis();
        
        // Ignore claps during cooldown
        if(currentTime - lastClapTime < CLAP_COOLDOWN_MS) {
            return;
        }
        
        clapCount++;
        lastClapTime = currentTime;
        
        if(clapCount == 1) {
            firstClapTime = currentTime;
        }
        
        #if DEBUG_SENSORS
        Serial.printf("[SOUND] 👏 Clap #%d detected\n", clapCount);
        #endif
        
        // Check if wake pattern is complete
        if(clapCount >= WAKE_PATTERN_CLAPS) {
            unsigned long totalTime = currentTime - firstClapTime;
            
            if(totalTime <= CLAP_TIMEOUT_MS) {
                wakeWordDetected = true;
                Serial.println("[SOUND] 🎯 Wake word detected!");
                clapCount = 0; // Reset for next time
            } else {
                // Claps too slow, reset
                clapCount = 0;
                firstClapTime = 0;
            }
        }
    }

    // ========================================================================
    // WAKE WORD STATUS
    // ========================================================================

    bool isWakeWordDetected() {
        bool result = wakeWordDetected;
        if(result) {
            wakeWordDetected = false; // Clear flag after reading
        }
        return result;
    }

    bool isWaitingForMoreClaps() {
        return clapCount > 0 && clapCount < WAKE_PATTERN_CLAPS;
    }

    int getClapCount() {
        return clapCount;
    }

    // Reset clap detection
    void reset() {
        clapCount = 0;
        firstClapTime = 0;
        lastClapTime = 0;
        wakeWordDetected = false;
    }

    // ========================================================================
    // CONFIGURATION
    // ========================================================================

    // Manually trigger wake word (for testing)
    void triggerWakeWord() {
        wakeWordDetected = true;
        Serial.println("[SOUND] Wake word manually triggered");
    }

    // Disable wake word temporarily
    void disableWakeWord() {
        reset();
    }

    // ========================================================================
    // DIAGNOSTICS
    // ========================================================================

    void printStatus() {
        Serial.println("\n[SOUND] Sensor Status:");
        Serial.print("  Initialized: ");
        Serial.println(isInitialized ? "Yes" : "No");
        Serial.print("  Current State: ");
        Serial.println(isSoundDetected() ? "SOUND DETECTED" : "Silent");
        Serial.print("  Clap Count: ");
        Serial.println(clapCount);
        Serial.print("  Wake Word: ");
        Serial.println(wakeWordDetected ? "DETECTED ✓" : "Not detected");
        
        if(clapCount > 0) {
            unsigned long timeSinceFirst = millis() - firstClapTime;
            Serial.print("  Time since first clap: ");
            Serial.print(timeSinceFirst);
            Serial.println(" ms");
        }
    }

    // Monitor sensor continuously
    void monitor(int duration = 10) {
        Serial.printf("\n[SOUND] Monitoring sensor for %d seconds...\n", duration);
        Serial.println("Make some noise or clap to test!");
        
        reset();
        unsigned long startTime = millis();
        int detections = 0;
        
        while(millis() - startTime < duration * 1000) {
            update();
            
            if(isSoundDetected()) {
                detections++;
                Serial.print("🔊 ");
            } else {
                Serial.print("· ");
            }
            
            if(isWakeWordDetected()) {
                Serial.println("\n✓ WAKE WORD DETECTED!");
            }
            
            delay(100);
        }
        
        Serial.printf("\n[SOUND] Monitoring complete. Detections: %d\n", detections);
    }

    // Test clap detection
    void testClapDetection() {
        Serial.println("\n[SOUND] Clap Detection Test");
        Serial.printf("Clap %d times quickly (within %d ms)...\n", 
                     WAKE_PATTERN_CLAPS, CLAP_TIMEOUT_MS);
        
        reset();
        unsigned long startTime = millis();
        
        while(millis() - startTime < 10000) { // 10 second timeout
            update();
            
            if(isWakeWordDetected()) {
                Serial.println("✓ SUCCESS! Wake word detected!");
                return;
            }
            
            delay(10);
        }
        
        Serial.println("✗ No wake word detected. Try adjusting sensitivity pot.");
    }

    // ========================================================================
    // CALIBRATION HELPER
    // ========================================================================

    void calibrate() {
        Serial.println("\n[SOUND] Calibration Mode");
        Serial.println("Adjust the onboard potentiometer until:");
        Serial.println("  - LED is OFF in quiet environment");
        Serial.println("  - LED turns ON when you clap");
        Serial.println("\nMonitoring for 30 seconds...\n");
        
        unsigned long startTime = millis();
        bool lastDetected = false;
        
        while(millis() - startTime < 30000) {
            bool detected = isSoundDetected();
            
            if(detected != lastDetected) {
                Serial.print(detected ? "SOUND 🔊" : "QUIET ·");
                Serial.print("  (");
                Serial.print((millis() - startTime) / 1000);
                Serial.println("s)");
                lastDetected = detected;
            }
            
            delay(50);
        }
        
        Serial.println("\n[SOUND] Calibration complete");
    }
};

#endif // KY038_H