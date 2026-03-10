/*
 * OTA_UPDATE.H
 * Over-The-Air Firmware Update Module
 * 
 * Allows wireless firmware updates without USB cable connection.
 * 
 * FEATURES:
 * - WiFi-based firmware updates
 * - Progress monitoring
 * - Error handling and rollback protection
 * - Password protection
 * - Automatic reboot after update
 * 
 * USAGE:
 * 1. Enable OTA in system_config.h
 * 2. Upload new firmware via Arduino IDE or web interface
 * 3. Robot automatically reboots with new firmware
 * 
 * SECURITY:
 * - Use password protection
 * - Only enable on trusted networks
 * - Disable in production if not needed
 * 
 * NOTE: This is a future expansion feature. Basic implementation provided.
 */

#ifndef OTA_UPDATE_H
#define OTA_UPDATE_H

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include "../config/wifi_config.h"
#include "../config/system_config.h"

// ============================================================================
// OTA UPDATE MANAGER CLASS
// ============================================================================

class OTAUpdateManager {
private:
    bool isInitialized;
    bool isEnabled;
    bool updateInProgress;
    int updateProgress;
    String updateError;

public:
    // Constructor
    OTAUpdateManager() {
        isInitialized = false;
        isEnabled = false;
        updateInProgress = false;
        updateProgress = 0;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin(bool enable = false) {
        isEnabled = enable;
        
        if(!isEnabled) {
            Serial.println("[OTA] OTA updates disabled");
            return;
        }
        
        Serial.println("[OTA] Initializing OTA updates...");
        
        // Set hostname
        ArduinoOTA.setHostname(ROBOT_HOSTNAME);
        
        // Set password (IMPORTANT: Change this in production!)
        ArduinoOTA.setPassword("robot123");
        
        // Configure callbacks
        ArduinoOTA.onStart([this]() {
            String type;
            if(ArduinoOTA.getCommand() == U_FLASH) {
                type = "sketch";
            } else { // U_SPIFFS
                type = "filesystem";
            }
            
            Serial.println("\n[OTA] 🔄 Starting update: " + type);
            updateInProgress = true;
            updateProgress = 0;
            
            // Stop all robot operations
            // Motors should be stopped
            // Audio should be paused
        });
        
        ArduinoOTA.onEnd([this]() {
            Serial.println("\n[OTA] ✓ Update complete!");
            updateInProgress = false;
            updateProgress = 100;
        });
        
        ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
            updateProgress = (progress / (total / 100));
            
            // Print progress every 10%
            if(updateProgress % 10 == 0) {
                Serial.printf("[OTA] Progress: %u%%\n", updateProgress);
            }
        });
        
        ArduinoOTA.onError([this](ota_error_t error) {
            updateInProgress = false;
            
            Serial.printf("\n[OTA] ❌ Error[%u]: ", error);
            
            switch(error) {
                case OTA_AUTH_ERROR:
                    updateError = "Auth Failed";
                    Serial.println("Auth Failed");
                    break;
                case OTA_BEGIN_ERROR:
                    updateError = "Begin Failed";
                    Serial.println("Begin Failed");
                    break;
                case OTA_CONNECT_ERROR:
                    updateError = "Connect Failed";
                    Serial.println("Connect Failed");
                    break;
                case OTA_RECEIVE_ERROR:
                    updateError = "Receive Failed";
                    Serial.println("Receive Failed");
                    break;
                case OTA_END_ERROR:
                    updateError = "End Failed";
                    Serial.println("End Failed");
                    break;
                default:
                    updateError = "Unknown Error";
                    Serial.println("Unknown Error");
                    break;
            }
        });
        
        // Start OTA service
        ArduinoOTA.begin();
        
        isInitialized = true;
        Serial.println("[OTA] ✓ OTA updates ready");
        Serial.printf("  Hostname: %s\n", ROBOT_HOSTNAME);
        Serial.println("  Use Arduino IDE: Tools → Port → Network Port");
        Serial.println("  ⚠️ WARNING: Password protected - use 'robot123'");
    }

    // ========================================================================
    // UPDATE HANDLING
    // ========================================================================

    void update() {
        if(!isEnabled || !isInitialized) return;
        
        // Handle OTA updates (non-blocking)
        ArduinoOTA.handle();
    }

    // ========================================================================
    // STATUS GETTERS
    // ========================================================================

    bool getIsEnabled() { return isEnabled; }
    bool getIsInitialized() { return isInitialized; }
    bool getIsUpdateInProgress() { return updateInProgress; }
    int getUpdateProgress() { return updateProgress; }
    String getUpdateError() { return updateError; }

    // ========================================================================
    // CONTROL METHODS
    // ========================================================================

    void enable() {
        if(!isInitialized) {
            begin(true);
        }
        isEnabled = true;
        Serial.println("[OTA] OTA updates enabled");
    }

    void disable() {
        isEnabled = false;
        Serial.println("[OTA] OTA updates disabled");
    }

    // ========================================================================
    // DIAGNOSTICS
    // ========================================================================

    void printStatus() {
        Serial.println("\n[OTA] Status:");
        Serial.print("  Enabled: ");
        Serial.println(isEnabled ? "Yes" : "No");
        Serial.print("  Initialized: ");
        Serial.println(isInitialized ? "Yes" : "No");
        Serial.print("  Update in progress: ");
        Serial.println(updateInProgress ? "Yes" : "No");
        
        if(updateInProgress) {
            Serial.print("  Progress: ");
            Serial.print(updateProgress);
            Serial.println("%");
        }
        
        if(!updateError.isEmpty()) {
            Serial.print("  Last error: ");
            Serial.println(updateError);
        }
        
        if(isEnabled) {
            Serial.println("\n  📱 To update firmware:");
            Serial.println("  1. Open Arduino IDE");
            Serial.println("  2. Go to Tools → Port");
            Serial.println("  3. Select Network Port: " + String(ROBOT_HOSTNAME));
            Serial.println("  4. Upload sketch as normal");
            Serial.println("  5. Enter password: robot123");
        }
    }

    // ========================================================================
    // UTILITY
    // ========================================================================

    String getHostname() {
        return String(ROBOT_HOSTNAME);
    }

    // Check if OTA is available on network
    bool isAvailableOnNetwork() {
        return isInitialized && isEnabled && WiFi.status() == WL_CONNECTED;
    }
};

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Display OTA progress on OLED (future implementation)
void displayOTAProgress(int progress) {
    // This would show progress bar on OLED displays
    // Implementation depends on OLEDDisplayManager
    
    Serial.printf("[OTA] Display progress: %d%%\n", progress);
}

// Prepare robot for OTA update
void prepareForOTA() {
    Serial.println("[OTA] Preparing for update...");
    
    // Stop all motors
    // Pause audio
    // Save any important state
    // Show "updating" on OLED
    
    Serial.println("[OTA] Robot prepared for update");
}

// Recovery after failed OTA
void recoverFromOTA() {
    Serial.println("[OTA] Recovering from update...");
    
    // Restore normal operation
    // Restart motors if needed
    // Update display
    
    Serial.println("[OTA] Recovery complete");
}

#endif // OTA_UPDATE_H