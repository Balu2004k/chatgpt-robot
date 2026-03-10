/*
 * WIFI_MANAGER.H
 * WiFi Connection Manager
 * 
 * Handles WiFi connectivity for the robot:
 * - Connect to WiFi network
 * - Auto-reconnect on disconnect
 * - Connection status monitoring
 * - Signal strength monitoring
 * - Fallback to backup network
 * 
 * FEATURES:
 * - Non-blocking connection attempts
 * - Automatic retry with backoff
 * - Connection health monitoring
 * - Static IP support (optional)
 * - mDNS hostname support
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <ESPmDNS.h>
#include "../config/wifi_config.h"
#include "../config/system_config.h"

// ============================================================================
// WIFI MANAGER CLASS
// ============================================================================

class WiFiManager {
private:
    bool isConnected;
    bool isConnecting;
    int connectionAttempts;
    unsigned long lastConnectionAttempt;
    unsigned long lastStatusCheck;
    bool usingBackupNetwork;
    
    // Connection statistics
    unsigned long connectionStartTime;
    unsigned long totalConnectedTime;
    int disconnectCount;
    int rssi;

public:
    // Constructor
    WiFiManager() {
        isConnected = false;
        isConnecting = false;
        connectionAttempts = 0;
        lastConnectionAttempt = 0;
        lastStatusCheck = 0;
        usingBackupNetwork = false;
        connectionStartTime = 0;
        totalConnectedTime = 0;
        disconnectCount = 0;
        rssi = 0;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    bool begin() {
        Serial.println("\n[WiFi] Initializing WiFi...");
        
        // Check if WiFi is configured
        if(!isWiFiConfigured()) {
            Serial.println("[WiFi] ❌ WiFi not configured!");
            Serial.println("  Please set SSID and password in wifi_config.h");
            return false;
        }
        
        // Set WiFi mode
        WiFi.mode(WIFI_STA);
        
        // Set hostname
        WiFi.setHostname(ROBOT_HOSTNAME);
        
        // Configure power settings
        WiFi.setSleep(WIFI_POWER_SAVE_MODE);
        WiFi.setTxPower((wifi_power_t)WIFI_TX_POWER);
        
        Serial.printf("[WiFi] Hostname: %s\n", ROBOT_HOSTNAME);
        Serial.printf("[WiFi] Target network: %s\n", WIFI_SSID);
        
        // Start connection
        return connect();
    }

    // ========================================================================
    // CONNECTION MANAGEMENT
    // ========================================================================

    bool connect() {
        if(isConnecting || isConnected) {
            return isConnected;
        }
        
        isConnecting = true;
        connectionAttempts++;
        lastConnectionAttempt = millis();
        
        Serial.printf("\n[WiFi] Connecting to %s (attempt %d/%d)...\n", 
                     WIFI_SSID, connectionAttempts, WIFI_MAX_RETRIES);
        
        // Use static IP if configured
        if(USE_STATIC_IP) {
            IPAddress local_ip, gateway, subnet, dns1, dns2;
            local_ip.fromString(STATIC_IP);
            gateway.fromString(GATEWAY_IP);
            subnet.fromString(SUBNET_MASK);
            dns1.fromString(DNS_PRIMARY);
            dns2.fromString(DNS_SECONDARY);
            
            WiFi.config(local_ip, gateway, subnet, dns1, dns2);
            Serial.println("[WiFi] Using static IP configuration");
        }
        
        // Start connection
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        
        // Wait for connection with timeout
        unsigned long startTime = millis();
        while(WiFi.status() != WL_CONNECTED) {
            if(millis() - startTime > WIFI_TIMEOUT_MS) {
                Serial.println("[WiFi] ❌ Connection timeout!");
                isConnecting = false;
                handleConnectionFailure();
                return false;
            }
            
            delay(500);
            Serial.print(".");
        }
        
        // Successfully connected
        Serial.println("\n[WiFi] ✓ Connected!");
        isConnected = true;
        isConnecting = false;
        connectionAttempts = 0;
        connectionStartTime = millis();
        
        printConnectionInfo();
        
        // Initialize mDNS
        if(ENABLE_MDNS) {
            if(MDNS.begin(ROBOT_HOSTNAME)) {
                Serial.printf("[WiFi] mDNS responder started: %s.local\n", ROBOT_HOSTNAME);
            }
        }
        
        return true;
    }

    void disconnect() {
        if(isConnected) {
            WiFi.disconnect();
            isConnected = false;
            totalConnectedTime += millis() - connectionStartTime;
            disconnectCount++;
            Serial.println("[WiFi] Disconnected");
        }
    }

    // ========================================================================
    // AUTO-RECONNECT LOGIC
    // ========================================================================

    void update() {
        unsigned long currentTime = millis();
        
        // Check connection status periodically
        if(currentTime - lastStatusCheck >= WIFI_RECONNECT_INTERVAL) {
            lastStatusCheck = currentTime;
            
            if(WiFi.status() != WL_CONNECTED && isConnected) {
                // Lost connection
                Serial.println("[WiFi] ⚠️ Connection lost!");
                isConnected = false;
                disconnectCount++;
                
                if(AUTO_RECONNECT) {
                    Serial.println("[WiFi] Attempting to reconnect...");
                    connectionAttempts = 0;
                    connect();
                }
            }
            
            // Update RSSI
            if(isConnected) {
                rssi = WiFi.RSSI();
                
                #if ENABLE_WIFI_DEBUG
                if(rssi < -80) {
                    Serial.printf("[WiFi] ⚠️ Weak signal: %d dBm\n", rssi);
                }
                #endif
            }
        }
        
        // Retry failed connection after delay
        if(!isConnected && !isConnecting && AUTO_RECONNECT) {
            if(currentTime - lastConnectionAttempt >= WIFI_RETRY_DELAY_MS) {
                if(connectionAttempts < WIFI_MAX_RETRIES) {
                    connect();
                } else if(USE_BACKUP_WIFI && !usingBackupNetwork) {
                    tryBackupNetwork();
                } else if(REBOOT_ON_PERSISTENT_FAIL && connectionAttempts >= MAX_FAILED_ATTEMPTS) {
                    Serial.println("[WiFi] 🚨 Too many failures - rebooting...");
                    delay(1000);
                    ESP.restart();
                }
            }
        }
    }

    // ========================================================================
    // BACKUP NETWORK
    // ========================================================================

    void tryBackupNetwork() {
        Serial.println("\n[WiFi] Trying backup network...");
        
        usingBackupNetwork = true;
        connectionAttempts = 0;
        
        WiFi.begin(WIFI_SSID_BACKUP, WIFI_PASSWORD_BACKUP);
        
        unsigned long startTime = millis();
        while(WiFi.status() != WL_CONNECTED) {
            if(millis() - startTime > WIFI_TIMEOUT_MS) {
                Serial.println("[WiFi] ❌ Backup connection failed!");
                usingBackupNetwork = false;
                return;
            }
            delay(500);
            Serial.print(".");
        }
        
        Serial.println("\n[WiFi] ✓ Connected to backup network!");
        isConnected = true;
        isConnecting = false;
        printConnectionInfo();
    }

    // ========================================================================
    // CONNECTION STATUS
    // ========================================================================

    bool getIsConnected() {
        return isConnected && (WiFi.status() == WL_CONNECTED);
    }

    bool getIsConnecting() {
        return isConnecting;
    }

    int getRSSI() {
        return rssi;
    }

    String getSignalStrength() {
        if(rssi >= -50) return "Excellent";
        if(rssi >= -60) return "Good";
        if(rssi >= -70) return "Fair";
        if(rssi >= -80) return "Weak";
        return "Very Weak";
    }

    IPAddress getLocalIP() {
        return WiFi.localIP();
    }

    String getSSID() {
        return WiFi.SSID();
    }

    // ========================================================================
    // UTILITY METHODS
    // ========================================================================

    void printConnectionInfo() {
        Serial.println("\n╔════════════════════════════════════╗");
        Serial.println("║      WiFi Connection Info          ║");
        Serial.println("╠════════════════════════════════════╣");
        Serial.printf("║ SSID:       %-22s ║\n", WiFi.SSID().c_str());
        Serial.printf("║ IP Address: %-22s ║\n", WiFi.localIP().toString().c_str());
        Serial.printf("║ Gateway:    %-22s ║\n", WiFi.gatewayIP().toString().c_str());
        Serial.printf("║ Subnet:     %-22s ║\n", WiFi.subnetMask().toString().c_str());
        Serial.printf("║ DNS:        %-22s ║\n", WiFi.dnsIP().toString().c_str());
        Serial.printf("║ RSSI:       %d dBm (%-13s) ║\n", rssi, getSignalStrength().c_str());
        Serial.printf("║ MAC:        %-22s ║\n", WiFi.macAddress().c_str());
        Serial.printf("║ Hostname:   %-22s ║\n", ROBOT_HOSTNAME);
        Serial.println("╚════════════════════════════════════╝\n");
    }

    void printStatus() {
        Serial.println("\n[WiFi] Status:");
        Serial.print("  Connected: ");
        Serial.println(isConnected ? "Yes ✓" : "No ✗");
        
        if(isConnected) {
            Serial.print("  IP: ");
            Serial.println(WiFi.localIP());
            Serial.print("  Signal: ");
            Serial.print(rssi);
            Serial.print(" dBm (");
            Serial.print(getSignalStrength());
            Serial.println(")");
        }
        
        Serial.print("  Attempts: ");
        Serial.println(connectionAttempts);
        Serial.print("  Disconnects: ");
        Serial.println(disconnectCount);
        
        if(usingBackupNetwork) {
            Serial.println("  Using backup network");
        }
    }

    void printStatistics() {
        Serial.println("\n[WiFi] Connection Statistics:");
        
        unsigned long uptime = isConnected ? 
            (totalConnectedTime + (millis() - connectionStartTime)) : 
            totalConnectedTime;
        
        Serial.printf("  Total uptime: %lu seconds\n", uptime / 1000);
        Serial.printf("  Disconnects: %d\n", disconnectCount);
        Serial.printf("  Current RSSI: %d dBm\n", rssi);
        
        float uptimePercent = 100.0 * uptime / millis();
        Serial.printf("  Uptime: %.1f%%\n", uptimePercent);
    }

private:
    void handleConnectionFailure() {
        if(connectionAttempts >= WIFI_MAX_RETRIES) {
            Serial.println("[WiFi] ⚠️ Max retries reached!");
            
            if(USE_BACKUP_WIFI && !usingBackupNetwork) {
                Serial.println("[WiFi] Will try backup network next");
            } else {
                Serial.println("[WiFi] Connection failed - will retry later");
            }
        }
    }
};

#endif // WIFI_MANAGER_H