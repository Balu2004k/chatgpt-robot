/*
 * API_CLIENT.H
 * HTTP API Client for Server Communication
 * 
 * Handles all communication with the Node.js server:
 * - Upload audio (WAV) to server for speech recognition
 * - Receive AI text response
 * - Download TTS audio (MP3) response
 * - Extract movement commands from AI response
 * 
 * COMMUNICATION FLOW:
 * 1. Record audio from microphone
 * 2. Upload WAV file to /upload endpoint
 * 3. Server processes with Whisper + ChatGPT + TTS
 * 4. Receive JSON response with text and audio filename
 * 5. Download MP3 from /download endpoint
 * 6. Play audio response
 * 7. Execute any movement commands
 */

#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include "../config/wifi_config.h"
#include "../config/system_config.h"

// ============================================================================
// API CLIENT CLASS
// ============================================================================

class APIClient {
private:
    HTTPClient http;
    bool isInitialized;
    int requestCount;
    int successCount;
    int failureCount;
    
    // Response data
    String lastResponse;
    String lastAudioFilename;
    String lastError;

public:
    // Constructor
    APIClient() {
        isInitialized = false;
        requestCount = 0;
        successCount = 0;
        failureCount = 0;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin() {
        Serial.println("[API] Initializing API client...");
        
        if(!isServerConfigured()) {
            Serial.println("[API] ❌ Server not configured!");
            Serial.println("  Set SERVER_IP in wifi_config.h");
            return;
        }
        
        Serial.printf("[API] Server: %s\n", getServerURL().c_str());
        isInitialized = true;
        Serial.println("[API] ✓ API client ready");
    }

    // ========================================================================
    // AUDIO UPLOAD (Speech Recognition)
    // ========================================================================

    bool uploadAudio(uint8_t* audioData, size_t audioSize) {
        if(!isInitialized) {
            Serial.println("[API] ❌ Not initialized!");
            return false;
        }
        
        Serial.println("\n[API] 📤 Uploading audio...");
        Serial.printf("  Size: %d bytes\n", audioSize);
        
        requestCount++;
        
        // Begin HTTP connection
        http.begin(getUploadURL());
        http.setTimeout(HTTP_TIMEOUT_MS);
        http.addHeader("Content-Type", "audio/wav");
        http.addHeader("User-Agent", HTTP_USER_AGENT);
        
        #if ENABLE_HTTP_DEBUG
        Serial.printf("[API] POST %s\n", getUploadURL().c_str());
        #endif
        
        // Send POST request with audio data
        int httpCode = http.POST(audioData, audioSize);
        
        if(httpCode > 0) {
            Serial.printf("[API] Response code: %d\n", httpCode);
            
            if(httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_CREATED) {
                // Get response
                String response = http.getString();
                lastResponse = response;
                
                #if ENABLE_HTTP_DEBUG
                Serial.println("[API] Response:");
                Serial.println(response);
                #endif
                
                // Parse JSON response
                parseResponse(response);
                
                http.end();
                successCount++;
                Serial.println("[API] ✓ Upload successful!");
                return true;
            } else {
                Serial.printf("[API] ❌ HTTP error: %d\n", httpCode);
                lastError = "HTTP " + String(httpCode);
            }
        } else {
            Serial.printf("[API] ❌ Connection failed: %s\n", 
                         http.errorToString(httpCode).c_str());
            lastError = http.errorToString(httpCode);
        }
        
        http.end();
        failureCount++;
        return false;
    }

    // ========================================================================
    // AUDIO DOWNLOAD (TTS Response)
    // ========================================================================

    bool downloadAudio(String filename, uint8_t** buffer, size_t* size) {
        if(!isInitialized) {
            Serial.println("[API] ❌ Not initialized!");
            return false;
        }
        
        Serial.println("\n[API] 📥 Downloading audio...");
        Serial.printf("  File: %s\n", filename.c_str());
        
        requestCount++;
        
        // Begin HTTP connection
        String url = getDownloadURL(filename);
        http.begin(url);
        http.setTimeout(HTTP_TIMEOUT_MS);
        
        #if ENABLE_HTTP_DEBUG
        Serial.printf("[API] GET %s\n", url.c_str());
        #endif
        
        // Send GET request
        int httpCode = http.GET();
        
        if(httpCode > 0) {
            Serial.printf("[API] Response code: %d\n", httpCode);
            
            if(httpCode == HTTP_CODE_OK) {
                // Get content length
                int len = http.getSize();
                Serial.printf("[API] File size: %d bytes\n", len);
                
                if(len <= 0 || len > MAX_AUDIO_FILE_SIZE) {
                    Serial.println("[API] ❌ Invalid file size!");
                    http.end();
                    failureCount++;
                    return false;
                }
                
                // Allocate buffer
                *buffer = (uint8_t*)malloc(len);
                if(*buffer == nullptr) {
                    Serial.println("[API] ❌ Memory allocation failed!");
                    http.end();
                    failureCount++;
                    return false;
                }
                
                // Download file
                WiFiClient* stream = http.getStreamPtr();
                *size = 0;
                
                while(http.connected() && (*size < len)) {
                    size_t available = stream->available();
                    if(available) {
                        int bytesRead = stream->readBytes(*buffer + *size, available);
                        *size += bytesRead;
                        
                        // Progress indicator
                        if(*size % 10000 == 0) {
                            Serial.print(".");
                        }
                    }
                    delay(1);
                }
                
                Serial.println();
                Serial.printf("[API] Downloaded: %d bytes\n", *size);
                
                http.end();
                successCount++;
                Serial.println("[API] ✓ Download successful!");
                return true;
            } else {
                Serial.printf("[API] ❌ HTTP error: %d\n", httpCode);
            }
        } else {
            Serial.printf("[API] ❌ Connection failed: %s\n", 
                         http.errorToString(httpCode).c_str());
        }
        
        http.end();
        failureCount++;
        return false;
    }

    // ========================================================================
    // SERVER HEALTH CHECK
    // ========================================================================

    bool checkServerStatus() {
        if(!isInitialized) return false;
        
        Serial.println("[API] Checking server status...");
        
        String url = getServerURL() + String(ENDPOINT_STATUS);
        http.begin(url);
        http.setTimeout(5000); // Short timeout for health check
        
        int httpCode = http.GET();
        http.end();
        
        if(httpCode == HTTP_CODE_OK) {
            Serial.println("[API] ✓ Server is online");
            return true;
        } else {
            Serial.printf("[API] ❌ Server offline (code: %d)\n", httpCode);
            return false;
        }
    }

    // ========================================================================
    // RESPONSE PARSING
    // ========================================================================

    void parseResponse(String json) {
        // Simple JSON parsing (for full implementation, use ArduinoJson library)
        // Expected format: {"text":"response text","audio":"filename.mp3","command":"forward"}
        
        // Extract text
        int textStart = json.indexOf("\"text\":\"") + 8;
        int textEnd = json.indexOf("\"", textStart);
        if(textStart > 7 && textEnd > textStart) {
            String text = json.substring(textStart, textEnd);
            Serial.printf("[API] AI Response: %s\n", text.c_str());
        }
        
        // Extract audio filename
        int audioStart = json.indexOf("\"audio\":\"") + 9;
        int audioEnd = json.indexOf("\"", audioStart);
        if(audioStart > 8 && audioEnd > audioStart) {
            lastAudioFilename = json.substring(audioStart, audioEnd);
            Serial.printf("[API] Audio file: %s\n", lastAudioFilename.c_str());
        }
        
        // Extract command (if present)
        int cmdStart = json.indexOf("\"command\":\"") + 11;
        int cmdEnd = json.indexOf("\"", cmdStart);
        if(cmdStart > 10 && cmdEnd > cmdStart) {
            String command = json.substring(cmdStart, cmdEnd);
            Serial.printf("[API] Command: %s\n", command.c_str());
        }
    }

    // ========================================================================
    // COMMAND EXTRACTION
    // ========================================================================

    String extractCommand(String text) {
        // Simple command detection from AI response text
        text.toLowerCase();
        
        if(text.indexOf("move forward") >= 0 || text.indexOf("go forward") >= 0 || 
           text.indexOf("go ahead") >= 0) {
            return "forward";
        }
        
        if(text.indexOf("move back") >= 0 || text.indexOf("go back") >= 0 || 
           text.indexOf("reverse") >= 0) {
            return "backward";
        }
        
        if(text.indexOf("turn left") >= 0 || text.indexOf("go left") >= 0) {
            return "left";
        }
        
        if(text.indexOf("turn right") >= 0 || text.indexOf("go right") >= 0) {
            return "right";
        }
        
        if(text.indexOf("turn around") >= 0 || text.indexOf("180") >= 0) {
            return "turnaround";
        }
        
        if(text.indexOf("stop") >= 0 || text.indexOf("halt") >= 0) {
            return "stop";
        }
        
        return "none";
    }

    // ========================================================================
    // STATUS GETTERS
    // ========================================================================

    String getLastResponse() { return lastResponse; }
    String getLastAudioFilename() { return lastAudioFilename; }
    String getLastError() { return lastError; }
    
    bool getIsInitialized() { return isInitialized; }
    int getRequestCount() { return requestCount; }
    int getSuccessCount() { return successCount; }
    int getFailureCount() { return failureCount; }
    
    float getSuccessRate() {
        if(requestCount == 0) return 0.0;
        return 100.0 * successCount / requestCount;
    }

    // ========================================================================
    // DIAGNOSTICS
    // ========================================================================

    void printStatus() {
        Serial.println("\n[API] Client Status:");
        Serial.print("  Initialized: ");
        Serial.println(isInitialized ? "Yes" : "No");
        Serial.print("  Server: ");
        Serial.println(getServerURL());
        Serial.printf("  Requests: %d\n", requestCount);
        Serial.printf("  Success: %d\n", successCount);
        Serial.printf("  Failures: %d\n", failureCount);
        Serial.printf("  Success rate: %.1f%%\n", getSuccessRate());
        
        if(!lastResponse.isEmpty()) {
            Serial.println("\n  Last response:");
            Serial.println("  " + lastResponse);
        }
        
        if(!lastError.isEmpty()) {
            Serial.println("\n  Last error:");
            Serial.println("  " + lastError);
        }
    }

    void printStatistics() {
        Serial.println("\n[API] Communication Statistics:");
        Serial.println("┌─────────────────┬────────┐");
        Serial.println("│ Metric          │ Value  │");
        Serial.println("├─────────────────┼────────┤");
        Serial.printf("│ Total Requests  │ %6d │\n", requestCount);
        Serial.printf("│ Successful      │ %6d │\n", successCount);
        Serial.printf("│ Failed          │ %6d │\n", failureCount);
        Serial.printf("│ Success Rate    │ %5.1f%% │\n", getSuccessRate());
        Serial.println("└─────────────────┴────────┘");
    }

    // Test server connection
    void test() {
        Serial.println("\n[API] Testing server connection...");
        
        if(!isInitialized) {
            Serial.println("  ❌ API client not initialized");
            return;
        }
        
        Serial.println("  1. Checking server status...");
        bool online = checkServerStatus();
        
        if(!online) {
            Serial.println("  ❌ Server is not responding");
            Serial.println("  Make sure Node.js server is running");
            Serial.printf("  Server URL: %s\n", getServerURL().c_str());
            return;
        }
        
        Serial.println("  ✓ Server is online and responding");
        Serial.println("\n[API] Test complete");
    }

    // ========================================================================
    // UTILITY
    // ========================================================================

    void resetStatistics() {
        requestCount = 0;
        successCount = 0;
        failureCount = 0;
        lastResponse = "";
        lastAudioFilename = "";
        lastError = "";
        Serial.println("[API] Statistics reset");
    }
};

#endif // API_CLIENT_H