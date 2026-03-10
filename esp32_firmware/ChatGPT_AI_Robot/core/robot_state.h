/*
 * ROBOT_STATE.H
 * State Machine Management for ChatGPT AI Robot
 * 
 * This file manages the robot's operational states and transitions.
 * The robot can be in one of several states at any time, and this
 * system ensures smooth transitions between them.
 * 
 * STATE FLOW:
 * IDLE → (wake word) → LISTENING → (audio captured) → THINKING → 
 * (response received) → SPEAKING → (finished) → IDLE
 * 
 * OBSTACLE_DETECTED can interrupt any state for safety
 */

#ifndef ROBOT_STATE_H
#define ROBOT_STATE_H

#include <Arduino.h>
#include "../config/system_config.h"

// ============================================================================
// STATE DEFINITIONS
// ============================================================================

// Robot operational states
enum RobotState {
    STATE_INITIALIZING,     // System startup, hardware initialization
    STATE_IDLE,             // Waiting for wake word (default state)
    STATE_LISTENING,        // Recording audio from microphone
    STATE_UPLOADING,        // Sending audio to server
    STATE_THINKING,         // Waiting for AI response from server
    STATE_DOWNLOADING,      // Receiving TTS audio from server
    STATE_SPEAKING,         // Playing audio response
    STATE_MOVING,           // Executing movement command
    STATE_OBSTACLE_DETECTED,// Emergency obstacle avoidance
    STATE_LOW_BATTERY,      // Low power mode
    STATE_ERROR,            // System error occurred
    STATE_WIFI_CONNECTING,  // Attempting WiFi connection
    STATE_OTA_UPDATE        // Firmware update in progress
};

// ============================================================================
// STATE MANAGER CLASS
// ============================================================================

class RobotStateManager {
private:
    RobotState currentState;
    RobotState previousState;
    unsigned long stateStartTime;
    unsigned long stateTimeout;
    bool stateChanged;
    
    // State history for debugging (last 5 states)
    static const int HISTORY_SIZE = 5;
    RobotState stateHistory[HISTORY_SIZE];
    int historyIndex;

public:
    // Constructor
    RobotStateManager() {
        currentState = STATE_INITIALIZING;
        previousState = STATE_INITIALIZING;
        stateStartTime = 0;
        stateTimeout = 0;
        stateChanged = false;
        historyIndex = 0;
        
        // Initialize history
        for(int i = 0; i < HISTORY_SIZE; i++) {
            stateHistory[i] = STATE_INITIALIZING;
        }
    }

    // ========================================================================
    // STATE CONTROL METHODS
    // ========================================================================

    // Set new state with optional timeout
    void setState(RobotState newState, unsigned long timeout = 0) {
        if(currentState != newState) {
            // Save to history
            stateHistory[historyIndex] = currentState;
            historyIndex = (historyIndex + 1) % HISTORY_SIZE;
            
            previousState = currentState;
            currentState = newState;
            stateStartTime = millis();
            stateTimeout = timeout;
            stateChanged = true;
            
            #if DEBUG_STATE_CHANGES
            Serial.print("[STATE] ");
            Serial.print(getStateName(previousState));
            Serial.print(" → ");
            Serial.println(getStateName(currentState));
            if(timeout > 0) {
                Serial.print("  Timeout: ");
                Serial.print(timeout);
                Serial.println(" ms");
            }
            #endif
        }
    }

    // Get current state
    RobotState getState() {
        return currentState;
    }

    // Get previous state
    RobotState getPreviousState() {
        return previousState;
    }

    // Check if state just changed
    bool hasStateChanged() {
        if(stateChanged) {
            stateChanged = false;
            return true;
        }
        return false;
    }

    // Check if current state has timed out
    bool hasTimedOut() {
        if(stateTimeout > 0) {
            return (millis() - stateStartTime) > stateTimeout;
        }
        return false;
    }

    // Get time elapsed in current state
    unsigned long getStateElapsedTime() {
        return millis() - stateStartTime;
    }

    // Get remaining time before timeout
    unsigned long getRemainingTime() {
        if(stateTimeout > 0) {
            unsigned long elapsed = millis() - stateStartTime;
            if(elapsed < stateTimeout) {
                return stateTimeout - elapsed;
            }
        }
        return 0;
    }

    // ========================================================================
    // STATE VALIDATION METHODS
    // ========================================================================

    // Check if in specific state
    bool isState(RobotState state) {
        return currentState == state;
    }

    // Check if in any of multiple states
    bool isStateAnyOf(RobotState states[], int count) {
        for(int i = 0; i < count; i++) {
            if(currentState == states[i]) {
                return true;
            }
        }
        return false;
    }

    // Check if robot is busy (not idle)
    bool isBusy() {
        return currentState != STATE_IDLE && 
               currentState != STATE_ERROR &&
               currentState != STATE_LOW_BATTERY;
    }

    // Check if robot can accept new commands
    bool canAcceptCommand() {
        return currentState == STATE_IDLE || 
               currentState == STATE_MOVING;
    }

    // Check if robot can be interrupted
    bool canInterrupt() {
        // Can interrupt most states except critical operations
        return currentState != STATE_INITIALIZING &&
               currentState != STATE_OTA_UPDATE &&
               currentState != STATE_UPLOADING &&
               currentState != STATE_DOWNLOADING;
    }

    // ========================================================================
    // STATE TRANSITION HELPERS
    // ========================================================================

    // Return to idle state
    void returnToIdle() {
        setState(STATE_IDLE);
    }

    // Handle obstacle detection (emergency interrupt)
    void handleObstacle() {
        if(canInterrupt()) {
            setState(STATE_OBSTACLE_DETECTED, 5000); // 5 second timeout
        }
    }

    // Handle low battery
    void handleLowBattery() {
        setState(STATE_LOW_BATTERY);
    }

    // Handle error condition
    void handleError() {
        setState(STATE_ERROR, 10000); // 10 second timeout, then retry
    }

    // Restore previous state (after obstacle or error)
    void restorePreviousState() {
        setState(previousState);
    }

    // ========================================================================
    // AUTOMATED STATE MANAGEMENT
    // ========================================================================

    // Call this in main loop to handle timeouts
    void update() {
        // Check for timeout
        if(hasTimedOut()) {
            #if DEBUG_STATE_CHANGES
            Serial.println("[STATE] Timeout! Returning to IDLE");
            #endif
            
            // Handle timeout based on current state
            switch(currentState) {
                case STATE_LISTENING:
                    // Recording took too long
                    Serial.println("[STATE] Listening timeout");
                    returnToIdle();
                    break;
                    
                case STATE_THINKING:
                    // Server didn't respond
                    Serial.println("[STATE] AI response timeout");
                    handleError();
                    break;
                    
                case STATE_OBSTACLE_DETECTED:
                    // Obstacle handling complete
                    returnToIdle();
                    break;
                    
                case STATE_ERROR:
                    // Error timeout, try to recover
                    returnToIdle();
                    break;
                    
                default:
                    // Generic timeout handling
                    returnToIdle();
                    break;
            }
        }

        // Auto-return to idle after long inactivity
        #if AUTO_RETURN_IDLE
        if(currentState == STATE_IDLE) {
            // Already idle, nothing to do
        } else if(getStateElapsedTime() > STATE_IDLE_TIMEOUT) {
            Serial.println("[STATE] Inactivity timeout");
            returnToIdle();
        }
        #endif
    }

    // ========================================================================
    // UTILITY METHODS
    // ========================================================================

    // Get human-readable state name
    const char* getStateName(RobotState state) {
        switch(state) {
            case STATE_INITIALIZING:     return "INITIALIZING";
            case STATE_IDLE:             return "IDLE";
            case STATE_LISTENING:        return "LISTENING";
            case STATE_UPLOADING:        return "UPLOADING";
            case STATE_THINKING:         return "THINKING";
            case STATE_DOWNLOADING:      return "DOWNLOADING";
            case STATE_SPEAKING:         return "SPEAKING";
            case STATE_MOVING:           return "MOVING";
            case STATE_OBSTACLE_DETECTED:return "OBSTACLE_DETECTED";
            case STATE_LOW_BATTERY:      return "LOW_BATTERY";
            case STATE_ERROR:            return "ERROR";
            case STATE_WIFI_CONNECTING:  return "WIFI_CONNECTING";
            case STATE_OTA_UPDATE:       return "OTA_UPDATE";
            default:                     return "UNKNOWN";
        }
    }

    // Get current state name
    const char* getCurrentStateName() {
        return getStateName(currentState);
    }

    // Print state history (for debugging)
    void printHistory() {
        Serial.println("[STATE] Recent history:");
        for(int i = 0; i < HISTORY_SIZE; i++) {
            int idx = (historyIndex + i) % HISTORY_SIZE;
            Serial.print("  ");
            Serial.print(i + 1);
            Serial.print(". ");
            Serial.println(getStateName(stateHistory[idx]));
        }
        Serial.print("  Current: ");
        Serial.println(getCurrentStateName());
    }

    // Get state as string for display on OLED
    String getStateDisplayString() {
        switch(currentState) {
            case STATE_INITIALIZING:     return "Starting...";
            case STATE_IDLE:             return "Ready";
            case STATE_LISTENING:        return "Listening...";
            case STATE_UPLOADING:        return "Sending...";
            case STATE_THINKING:         return "Thinking...";
            case STATE_DOWNLOADING:      return "Loading...";
            case STATE_SPEAKING:         return "Speaking";
            case STATE_MOVING:           return "Moving";
            case STATE_OBSTACLE_DETECTED:return "Obstacle!";
            case STATE_LOW_BATTERY:      return "Low Battery";
            case STATE_ERROR:            return "Error!";
            case STATE_WIFI_CONNECTING:  return "Connecting...";
            case STATE_OTA_UPDATE:       return "Updating...";
            default:                     return "Unknown";
        }
    }
};

#endif // ROBOT_STATE_H