/*
 * WIFI_CONFIG.H
 * WiFi Network Configuration for ESP32-S3
 * 
 * This file stores WiFi credentials and connection settings.
 * The robot needs WiFi to communicate with the Node.js server
 * for speech recognition and ChatGPT AI responses.
 * 
 * SECURITY NOTE: 
 * - Never commit this file with real credentials to public repositories
 * - Consider using a separate WiFi network for IoT devices
 * - Change default password after first setup
 */

#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

// ============================================================================
// PRIMARY WIFI NETWORK
// ============================================================================
// Your main WiFi network credentials
#define WIFI_SSID           "nani"      // Replace with your WiFi name
#define WIFI_PASSWORD       "Hemanth2001"  // Replace with your WiFi password

// ============================================================================
// BACKUP WIFI NETWORK (Optional - for redundancy)
// ============================================================================
// If primary network fails, robot will try this backup network
#define WIFI_SSID_BACKUP    "Balu"
#define WIFI_PASSWORD_BACKUP "11111111"
#define USE_BACKUP_WIFI     false  // Set to true to enable backup network

// ============================================================================
// WIFI CONNECTION SETTINGS
// ============================================================================
#define WIFI_TIMEOUT_MS         15000   // Maximum time to wait for connection (15 seconds)
#define WIFI_RETRY_DELAY_MS     5000    // Wait between retry attempts (5 seconds)
#define WIFI_MAX_RETRIES        3       // Number of connection attempts before giving up
#define WIFI_RECONNECT_INTERVAL 30000   // Check connection every 30 seconds

// ============================================================================
// WIFI POWER SETTINGS
// ============================================================================
// Adjust WiFi power to balance range vs battery life
// Options: WIFI_PS_NONE (no power saving), WIFI_PS_MIN_MODEM, WIFI_PS_MAX_MODEM
#define WIFI_POWER_SAVE_MODE    WIFI_PS_NONE  // No power saving for stable connection

// WiFi transmission power (0-84, higher = stronger signal but more power usage)
#define WIFI_TX_POWER           78  // 78 = 19.5 dBm (strong signal)

// ============================================================================
// SERVER CONNECTION SETTINGS
// ============================================================================
// Node.js server IP address and port
// IMPORTANT: Replace with your actual server IP address!
#define SERVER_IP           "192.168.29.185"  // Your PC's WiFi IP (auto-detected)
#define SERVER_PORT         3000              // Node.js server port

// Server endpoints
#define ENDPOINT_UPLOAD     "/upload"         // Audio upload endpoint
#define ENDPOINT_DOWNLOAD   "/download/"      // TTS audio download endpoint
#define ENDPOINT_STATUS     "/status"         // Server health check

// ============================================================================
// HTTP REQUEST SETTINGS
// ============================================================================
#define HTTP_TIMEOUT_MS         30000   // 30 seconds timeout for HTTP requests
#define HTTP_RETRY_ATTEMPTS     2       // Retry failed requests twice
#define HTTP_USER_AGENT        "ESP32-ChatGPT-Robot/1.0"

// ============================================================================
// AUDIO STREAMING SETTINGS
// ============================================================================
#define AUDIO_CHUNK_SIZE        4096    // Bytes per chunk when uploading audio
#define MAX_AUDIO_DURATION_SEC  10      // Maximum recording length (10 seconds)

// ============================================================================
// NETWORK STATUS INDICATORS
// ============================================================================
// These define what the robot should do during network operations
#define SHOW_WIFI_CONNECTING    true    // Display "connecting" eyes animation
#define SHOW_WIFI_CONNECTED     true    // Display "happy" eyes when connected
#define SHOW_WIFI_FAILED        true    // Display "sad" eyes if connection fails
#define BLINK_LED_ON_UPLOAD     false   // ESP32-S3 doesn't have built-in LED

// ============================================================================
// NETWORK DIAGNOSTICS
// ============================================================================
#define ENABLE_WIFI_DEBUG       true    // Print WiFi connection details to Serial
#define ENABLE_HTTP_DEBUG       true    // Print HTTP request/response details
#define PRINT_IP_ADDRESS        true    // Display IP address on OLED and Serial

// ============================================================================
// MDNS / HOSTNAME SETTINGS
// ============================================================================
#define ROBOT_HOSTNAME          "chatgpt-robot"  // Network hostname
#define ENABLE_MDNS             true             // Enable mDNS for easy discovery

// ============================================================================
// STATIC IP CONFIGURATION (Optional)
// ============================================================================
// Set to true if you want to use static IP instead of DHCP
#define USE_STATIC_IP           false

// Static IP settings (only used if USE_STATIC_IP is true)
#define STATIC_IP               "192.168.1.150"
#define GATEWAY_IP              "192.168.1.1"
#define SUBNET_MASK             "255.255.255.0"
#define DNS_PRIMARY             "8.8.8.8"        // Google DNS
#define DNS_SECONDARY           "8.8.4.4"        // Google DNS backup

// ============================================================================
// SSL/TLS SETTINGS (For secure HTTPS connections - future feature)
// ============================================================================
#define USE_HTTPS               false   // Set to true for encrypted connections
#define VERIFY_SSL_CERT         false   // Set to true to verify server certificate

// ============================================================================
// NETWORK RECOVERY SETTINGS
// ============================================================================
#define AUTO_RECONNECT          true    // Automatically reconnect if WiFi drops
#define REBOOT_ON_PERSISTENT_FAIL false // Reboot ESP32 if connection fails multiple times
#define MAX_FAILED_ATTEMPTS     10      // Reboot after this many failed attempts

// ============================================================================
// HELPER FUNCTIONS FOR VALIDATION
// ============================================================================
// Check if WiFi credentials are set (not default values)
inline bool isWiFiConfigured() {
    return (String(WIFI_SSID) != "YourWiFiName" && 
            String(WIFI_PASSWORD) != "YourWiFiPassword");
}

// Check if server IP is configured
inline bool isServerConfigured() {
    return (String(SERVER_IP) != "192.168.1.100");
}

// Build full server URL
inline String getServerURL() {
    return "http://" + String(SERVER_IP) + ":" + String(SERVER_PORT);
}

// Build upload endpoint URL
inline String getUploadURL() {
    return getServerURL() + String(ENDPOINT_UPLOAD);
}

// Build download endpoint URL with filename
inline String getDownloadURL(String filename) {
    return getServerURL() + String(ENDPOINT_DOWNLOAD) + filename;
}

#endif // WIFI_CONFIG_H