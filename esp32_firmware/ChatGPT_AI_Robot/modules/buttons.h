/*
 * BUTTONS.H
 * Physical Button Control (Future Expansion)
 * 
 * This module is prepared for future physical buttons to be added:
 * - Mode button (switch between modes)
 * - Reset button (return to idle)
 * - Emergency stop button (immediate halt)
 * - Volume up/down buttons
 * 
 * PLANNED FEATURES:
 * - Debouncing
 * - Long press detection
 * - Double-click detection
 * - Hold detection
 * 
 * NOTE: Currently not implemented as hardware not present.
 * Pins are reserved in pin_config.h
 */

#ifndef BUTTONS_H
#define BUTTONS_H

#include <Arduino.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// BUTTON CLASS (Individual button)
// ============================================================================

class Button {
private:
    uint8_t pin;
    const char* name;
    bool lastState;
    bool currentState;
    unsigned long lastDebounceTime;
    unsigned long pressStartTime;
    bool isPressed;
    bool longPressTriggered;
    
    // Configuration
    unsigned long debounceDelay;
    unsigned long longPressTime;
    bool pullupEnabled;

public:
    Button(uint8_t buttonPin, const char* buttonName, bool enablePullup = true) {
        pin = buttonPin;
        name = buttonName;
        pullupEnabled = enablePullup;
        lastState = HIGH;
        currentState = HIGH;
        lastDebounceTime = 0;
        pressStartTime = 0;
        isPressed = false;
        longPressTriggered = false;
        debounceDelay = 50;    // 50ms debounce
        longPressTime = 1000;  // 1 second for long press
    }

    void begin() {
        if(pullupEnabled) {
            pinMode(pin, INPUT_PULLUP);
        } else {
            pinMode(pin, INPUT);
        }
        currentState = digitalRead(pin);
        lastState = currentState;
        
        Serial.printf("[BUTTON] %s initialized on GPIO %d\n", name, pin);
    }

    // Update button state (call in main loop)
    void update() {
        bool reading = digitalRead(pin);
        
        // Debouncing logic
        if(reading != lastState) {
            lastDebounceTime = millis();
        }
        
        if((millis() - lastDebounceTime) > debounceDelay) {
            if(reading != currentState) {
                currentState = reading;
                
                // Button pressed (LOW if using pullup)
                if(currentState == LOW) {
                    pressStartTime = millis();
                    isPressed = true;
                    longPressTriggered = false;
                    Serial.printf("[BUTTON] %s pressed\n", name);
                }
                // Button released
                else {
                    unsigned long pressDuration = millis() - pressStartTime;
                    isPressed = false;
                    Serial.printf("[BUTTON] %s released (%lu ms)\n", name, pressDuration);
                }
            }
        }
        
        // Check for long press
        if(isPressed && !longPressTriggered) {
            if(millis() - pressStartTime >= longPressTime) {
                longPressTriggered = true;
                Serial.printf("[BUTTON] %s LONG PRESS\n", name);
            }
        }
        
        lastState = reading;
    }

    // Check if button was just pressed
    bool wasPressed() {
        return (currentState == LOW && lastState == HIGH);
    }

    // Check if button is currently pressed
    bool getIsPressed() {
        return isPressed;
    }

    // Check if long press occurred
    bool wasLongPressed() {
        bool result = longPressTriggered;
        if(result) {
            longPressTriggered = false; // Clear flag
        }
        return result;
    }

    const char* getName() { return name; }
};

// ============================================================================
// BUTTON MANAGER CLASS (Manages all buttons)
// ============================================================================

class ButtonManager {
private:
    Button* modeButton;
    Button* resetButton;
    Button* emergencyButton;
    
    bool buttonsEnabled;

public:
    ButtonManager() {
        modeButton = nullptr;
        resetButton = nullptr;
        emergencyButton = nullptr;
        buttonsEnabled = false;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin() {
        Serial.println("[BUTTONS] Initializing button manager...");
        
        // Check if button pins are configured
        if(BUTTON_MODE_PIN >= 0) {
            modeButton = new Button(BUTTON_MODE_PIN, "Mode");
            modeButton->begin();
            buttonsEnabled = true;
        }
        
        if(BUTTON_RESET_PIN >= 0) {
            resetButton = new Button(BUTTON_RESET_PIN, "Reset");
            resetButton->begin();
            buttonsEnabled = true;
        }
        
        if(EMERGENCY_STOP_PIN >= 0) {
            emergencyButton = new Button(EMERGENCY_STOP_PIN, "Emergency");
            emergencyButton->begin();
            buttonsEnabled = true;
        }
        
        if(buttonsEnabled) {
            Serial.println("[BUTTONS] ✓ Button manager ready");
        } else {
            Serial.println("[BUTTONS] ⚠️ No buttons configured (pins not set)");
        }
    }

    // ========================================================================
    // UPDATE (Call in main loop)
    // ========================================================================

    void update() {
        if(!buttonsEnabled) return;
        
        if(modeButton) modeButton->update();
        if(resetButton) resetButton->update();
        if(emergencyButton) emergencyButton->update();
    }

    // ========================================================================
    // BUTTON STATUS CHECKS
    // ========================================================================

    bool isModeButtonPressed() {
        return modeButton && modeButton->wasPressed();
    }

    bool isResetButtonPressed() {
        return resetButton && resetButton->wasPressed();
    }

    bool isEmergencyButtonPressed() {
        return emergencyButton && emergencyButton->getIsPressed();
    }

    bool isModeLongPressed() {
        return modeButton && modeButton->wasLongPressed();
    }

    bool isResetLongPressed() {
        return resetButton && resetButton->wasLongPressed();
    }

    // ========================================================================
    // UTILITY
    // ========================================================================

    bool areButtonsEnabled() {
        return buttonsEnabled;
    }

    void printStatus() {
        Serial.println("\n[BUTTONS] Status:");
        
        if(!buttonsEnabled) {
            Serial.println("  No buttons configured");
            Serial.println("  To enable: Set pin numbers in pin_config.h");
            return;
        }
        
        if(modeButton) {
            Serial.print("  Mode Button: ");
            Serial.println(modeButton->getIsPressed() ? "PRESSED" : "Released");
        }
        
        if(resetButton) {
            Serial.print("  Reset Button: ");
            Serial.println(resetButton->getIsPressed() ? "PRESSED" : "Released");
        }
        
        if(emergencyButton) {
            Serial.print("  Emergency Button: ");
            Serial.println(emergencyButton->getIsPressed() ? "PRESSED ⚠️" : "Released");
        }
    }

    // ========================================================================
    // CLEANUP
    // ========================================================================

    ~ButtonManager() {
        if(modeButton) delete modeButton;
        if(resetButton) delete resetButton;
        if(emergencyButton) delete emergencyButton;
    }
};

// ============================================================================
// FUTURE EXPANSION IDEAS
// ============================================================================

/*
 * POTENTIAL BUTTON FUNCTIONS:
 * 
 * 1. MODE BUTTON:
 *    - Short press: Cycle through modes (Voice, Manual, Auto)
 *    - Long press: Enter configuration mode
 * 
 * 2. RESET BUTTON:
 *    - Short press: Return to idle state
 *    - Long press: Reboot system
 * 
 * 3. EMERGENCY STOP:
 *    - Any press: Immediate motor stop
 *    - Hold: Keep motors disabled
 * 
 * 4. VOLUME BUTTONS:
 *    - Up/Down: Adjust speaker volume
 * 
 * 5. RECORD BUTTON:
 *    - Hold to record voice command (manual trigger)
 * 
 * IMPLEMENTATION NOTES:
 * - Add physical buttons to your robot
 * - Configure pins in pin_config.h
 * - Uncomment and expand functionality here
 * - Connect logic to main robot behavior
 */

#endif // BUTTONS_H