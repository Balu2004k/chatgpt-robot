/*
 * ╔═══════════════════════════════════════════════════════════════════════╗
 * ║                     CHATGPT AI ROBOT                                  ║
 * ║                    Main Application File                              ║
 * ╚═══════════════════════════════════════════════════════════════════════╝
 * 
 * ESP32-S3 AI-Powered Voice-Controlled Robot
 * 
 * FEATURES:
 * - Voice activation via clap detection
 * - Speech recognition (Whisper API)
 * - AI responses (ChatGPT)
 * - Text-to-speech (TTS)
 * - Autonomous obstacle avoidance
 * - Expressive OLED "eyes"
 * - Movement commands execution
 * 
 * HARDWARE:
 * - ESP32-S3-N16R8
 * - Dual 1.3" OLED displays (eyes)
 * - 3x HC-SR04 ultrasonic sensors
 * - L298N motor driver + 2 DC motors
 * - INMP441 I2S microphone
 * - DFPlayer Mini (audio playback)
 * - KY-038 sound sensor
 * - 18650 battery + charging circuit
 * 
 * AUTHOR: Your Name
 * VERSION: 1.0.0
 * DATE: 2024
 */

// ============================================================================
// INCLUDE ALL MODULES
// ============================================================================

// Configuration
#include "config/pin_config.h"
#include "config/wifi_config.h"
#include "config/system_config.h"

// Core System
#include "core/robot_state.h"
#include "core/task_manager.h"
#include "core/power_monitor.h"

// Hardware Modules
#include "modules/motors.h"
#include "modules/ultrasonic.h"
#include "modules/oled_display.h"
#include "modules/faces.h"
#include "modules/inmp441_audio.h"
#include "modules/dfplayer.h"
#include "modules/ky038.h"
#include "modules/buttons.h"

// Network
#include "network/wifi_manager.h"
#include "network/api_client.h"
#include "network/ota_update.h"

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

// Core system
RobotStateManager stateManager;
TaskManager taskManager;
PowerMonitor powerMonitor;

// Hardware modules
// MotorController motors;
// UltrasonicManager ultrasonic;
OLEDDisplayManager display;
FaceManager faces;
INMP441Microphone microphone;
DFPlayerController dfplayer;
SoundSensor soundSensor;
ButtonManager buttons;

// Network
WiFiManager wifiManager;
APIClient apiClient;
OTAUpdateManager otaManager;

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

// Audio recording
bool isRecording = false;
unsigned long recordingStartTime = 0;

// Command execution
String currentCommand = "none";
bool executingCommand = false;

// ============================================================================
// SETUP - INITIALIZATION
// ============================================================================

void setup() {
    // Initialize serial communication
    Serial.begin(SERIAL_BAUD_RATE);
    
    // For ESP32-S3 USB CDC: wait up to 5 seconds for serial monitor to connect
    unsigned long start = millis();
    while(!Serial && (millis() - start < 5000)) {
        delay(100);
    }
    
    delay(500);
    Serial.println("\n\n[BOOT] SERIAL CONNECTED");
    
    printWelcomeBanner();
    
    Serial.println("\n🤖 INITIALIZING ROBOT SYSTEMS...\n");
    Serial.printf("💾 Free heap at start: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("💾 PSRAM size: %d bytes\n", ESP.getPsramSize());
    Serial.printf("💾 Flash size: %d bytes\n", ESP.getFlashChipSize());
    
    // ========================================================================
    // PHASE 1: CORE SYSTEMS
    // ========================================================================
    
    Serial.println("┌─────────────────────────────────────┐");
    Serial.println("│  PHASE 1: Core Systems              │");
    Serial.println("└─────────────────────────────────────┘");
    
    // Initialize state manager
    stateManager.setState(STATE_INITIALIZING);
    
    // Initialize power monitoring
    Serial.println("[DEBUG] Power Monitor Init...");
    powerMonitor.begin();
    powerMonitor.update();
    Serial.printf("[POWER] Voltage: %.2fV\n", powerMonitor.getVoltage());
    
    // Battery check disabled until voltage divider is wired correctly
    // Uncomment when battery circuit is ready:
    // if(powerMonitor.isCriticalBattery()) {
    //     Serial.println("❌ CRITICAL BATTERY! Please charge before use.");
    //     stateManager.setState(STATE_LOW_BATTERY);
    //     while(1) { delay(1000); }
    // }
    
    Serial.printf("💾 Free heap after Phase 1: %d bytes\n", ESP.getFreeHeap());
    Serial.println("✓ Core systems initialized\n");
    
    // ========================================================================
    // PHASE 2: DISPLAY & FEEDBACK
    // ========================================================================
    
    Serial.println("┌─────────────────────────────────────┐");
    Serial.println("│  PHASE 2: Display & Feedback        │");
    Serial.println("└─────────────────────────────────────┘");
    Serial.println("[DEBUG] Starting OLED init...");
    
    if(!display.begin()) {
        Serial.println("❌ OLED displays failed! Continuing...");
    } else {
        display.showText("BOOT", 2);
        delay(500);
    }
    
    Serial.printf("💾 Free heap after Phase 2: %d bytes\n", ESP.getFreeHeap());
    Serial.println("✓ Display initialized\n");
    
    // ========================================================================
    // PHASE 3: MOTOR & SENSORS
    // ========================================================================
    
    // --- Motors & Sensors ---
    /*
    #if ENABLE_MOTORS
    Serial.println("[DEBUG] Starting motors...");
    motors.begin();
    #endif

    #if ENABLE_ULTRASONIC
    Serial.println("[DEBUG] Starting ultrasonic...");
    ultrasonic.begin();
    #endif
    */
    
    Serial.println("[DEBUG] Starting sound sensor...");
    soundSensor.begin();
    
    display.showText("INIT", 2);
    delay(500);
    
    Serial.printf("💾 Free heap after Phase 3: %d bytes\n", ESP.getFreeHeap());
    Serial.println("✓ Motors and sensors ready\n");
    
    // ========================================================================
    // PHASE 4: AUDIO SYSTEM
    // ========================================================================
    
    Serial.println("┌─────────────────────────────────────┐");
    Serial.println("│  PHASE 4: Audio System              │");
    Serial.println("└─────────────────────────────────────┘");
    Serial.printf("[DEBUG] Free heap before audio init: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("[DEBUG] Free PSRAM: %d bytes\n", ESP.getFreePsram());
    
    // --- Microphone (INMP441 I2S) ---
    Serial.println("[DEBUG] Starting microphone...");
    bool micOK = microphone.begin();
    if(!micOK) {
        Serial.println("⚠️  Microphone failed — robot will work without voice recording");
    } else {
        Serial.println("[DEBUG] Microphone OK.");
    }
    Serial.printf("[DEBUG] Free heap after mic init: %d bytes\n", ESP.getFreeHeap());
    
    // --- DFPlayer Mini ---
    Serial.println("[DEBUG] Starting DFPlayer...");
    dfplayer.begin();
    dfplayer.setVolume(DFPLAYER_VOLUME);
    delay(300);
    dfplayer.playStartup(); // 🎵 Play startup jingle!
    delay(2000);
    
    Serial.printf("💾 Free heap after Phase 4: %d bytes\n", ESP.getFreeHeap());
    Serial.println("✓ Audio system initialized\n");
    
    // ========================================================================
    // PHASE 5: NETWORK CONNECTION
    // ========================================================================
    
    Serial.println("┌─────────────────────────────────────┐");
    Serial.println("│  PHASE 5: Network Connection        │");
    Serial.println("└─────────────────────────────────────┘");
    
    stateManager.setState(STATE_WIFI_CONNECTING);
    display.drawThinkingEyes();
    display.showText("WiFi", 2);
    
    if(!wifiManager.begin()) {
        Serial.println("❌ WiFi connection failed!");
        Serial.println("Robot will work in offline mode (no AI features)");
        display.showText("NO WiFi", 1);
        delay(2000);
    } else {
        // Initialize API client
        apiClient.begin();
        apiClient.test();
        
        // Initialize OTA (optional)
        otaManager.begin(false); // Disabled by default
        
        display.drawHappyEyes();
        delay(1000);
    }
    
    Serial.println("✓ Network initialized\n");
    
    // ========================================================================
    // INITIALIZATION COMPLETE
    // ========================================================================
    
    Serial.println("\n╔═══════════════════════════════════════╗");
    Serial.println("║  🤖 ROBOT INITIALIZATION COMPLETE! ✓  ║");
    Serial.println("╚═══════════════════════════════════════╝\n");
    
    stateManager.setState(STATE_IDLE);
    display.drawNeutralEyes();
    
    printSystemStatus();
    printInstructions();
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
    // Performance monitoring
    taskManager.beginLoop();
    
    // ========================================================================
    // CRITICAL TASKS (Always run)
    // ========================================================================
    
    // Update state machine
    if(taskManager.shouldUpdateState()) {
        stateManager.update();
    }
    
    // Check for obstacles (safety critical)
    if(taskManager.shouldCheckSensors()) {
        #if ENABLE_ULTRASONIC
        ultrasonic.updateAll();
        #endif
        
        #if ENABLE_ULTRASONIC && ENABLE_MOTORS
        if(ultrasonic.hasCriticalObstacle() && motors.getIsMoving()) {
            Serial.println("🚨 CRITICAL OBSTACLE - EMERGENCY STOP!");
            motors.emergencyStop();
            stateManager.handleObstacle();
            display.drawSurprisedEyes();
        }
        #endif
    }
    
    // Monitor power
    if(taskManager.shouldCheckBattery()) {
        powerMonitor.update();
        
        if(powerMonitor.shouldShutdown()) {
            Serial.println("🔋 CRITICAL BATTERY - SHUTTING DOWN!");
            // motors.stop();
            display.showText("LOW BAT", 2);
            powerMonitor.emergencyShutdown();
        }
    }
    
    // Update motors (soft start/stop)
    // motors.update();
    
    // ========================================================================
    // STATE-BASED BEHAVIOR
    // ========================================================================
    
    RobotState currentState = stateManager.getState();
    
    switch(currentState) {
        
        case STATE_IDLE:
            handleIdleState();
            break;
            
        case STATE_LISTENING:
            handleListeningState();
            break;
            
        case STATE_UPLOADING:
            handleUploadingState();
            break;
            
        case STATE_THINKING:
            handleThinkingState();
            break;
            
        case STATE_DOWNLOADING:
            handleDownloadingState();
            break;
            
        case STATE_SPEAKING:
            handleSpeakingState();
            break;
            
        case STATE_MOVING:
            handleMovingState();
            break;
            
        case STATE_OBSTACLE_DETECTED:
            handleObstacleState();
            break;
            
        case STATE_LOW_BATTERY:
            handleLowBatteryState();
            break;
            
        case STATE_ERROR:
            handleErrorState();
            break;
            
        default:
            break;
    }
    
    // ========================================================================
    // PERIODIC TASKS
    // ========================================================================
    
    // Update display
    if(taskManager.shouldUpdateDisplay()) {
        display.update();
        
        // Random blink
        if(taskManager.shouldBlink() && currentState == STATE_IDLE) {
            display.blink();
        }
    }
    
    // Check WiFi connection
    if(taskManager.shouldCheckWiFi()) {
        wifiManager.update();
    }
    
    // Handle OTA updates
    otaManager.update();
    
    // Heartbeat
    if(taskManager.shouldHeartbeat()) {
        #if DEBUG_MODE
        Serial.print("💓 ");
        #endif
    }
    
    // Performance monitoring
    taskManager.endLoop();
}

// ============================================================================
// STATE HANDLERS
// ============================================================================

void handleIdleState() {
    // Display neutral expression
    if(stateManager.hasStateChanged()) {
        display.drawNeutralEyes();
    }
    
    // Check for wake word (clap detection)
    if(taskManager.shouldCheckSound()) {
        soundSensor.update();
        
        if(soundSensor.isWakeWordDetected()) {
            Serial.println("\n🎯 WAKE WORD DETECTED!");
            stateManager.setState(STATE_LISTENING, STATE_LISTENING_TIMEOUT);
            display.drawSurprisedEyes();
        }
    }
}

void handleListeningState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("🎤 LISTENING...");
        display.drawSurprisedEyes();
        dfplayer.playListening(); // 🔔 Beep to signal recording start
        delay(600);               // Short beep then start recording
        microphone.startRecording();
        isRecording = true;
        recordingStartTime = millis();
    }
    
    // Capture audio
    if(isRecording) {
        microphone.captureAudio();
        
        // Check for silence (end of speech)
        if(microphone.isSilent() && microphone.hasVoiceActivity()) {
            Serial.println("🔇 Silence detected - stopping recording");
            microphone.stopRecording();
            isRecording = false;
            
            // Move to upload state
            stateManager.setState(STATE_UPLOADING, HTTP_TIMEOUT_MS);
        }
        
        // Timeout check
        if(millis() - recordingStartTime > RECORD_DURATION_SEC * 1000) {
            Serial.println("⏱️ Recording timeout");
            microphone.stopRecording();
            isRecording = false;
            stateManager.setState(STATE_UPLOADING, HTTP_TIMEOUT_MS);
        }
    }
}

void handleUploadingState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("📤 UPLOADING AUDIO...");
        display.drawThinkingEyes();
        display.showText("Upload", 1);
        dfplayer.playThinking(); // 🤔 Play thinking sound while uploading
        
        // Get WAV data
        size_t wavSize = 0;
        uint8_t* wavData = microphone.getWAVData(&wavSize);
        
        if(wavData != nullptr) {
            // Upload to server
            bool success = apiClient.uploadAudio(wavData, wavSize);
            free(wavData);
            
            if(success) {
                stateManager.setState(STATE_THINKING, STATE_THINKING_TIMEOUT);
            } else {
                Serial.println("❌ Upload failed!");
                stateManager.handleError();
                display.drawSadEyes();
            }
        } else {
            Serial.println("❌ No audio data!");
            stateManager.handleError();
        }
    }
}

void handleThinkingState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("🤔 THINKING (waiting for AI)...");
        display.drawThinkingEyes();
        display.showText("Think", 1);
    }
    
    // Show thinking animation
    static unsigned long lastAnimTime = 0;
    if(millis() - lastAnimTime > 500) {
        lastAnimTime = millis();
        display.drawThinkingEyes();
    }
    
    // Response should come via server callback
    // For now, timeout will trigger state change
}

void handleDownloadingState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("📥 DOWNLOADING RESPONSE...");
        display.drawHappyEyes();
        
        // Get audio filename from API response
        String filename = apiClient.getLastAudioFilename();
        
        if(!filename.isEmpty()) {
            uint8_t* audioBuffer = nullptr;
            size_t audioSize = 0;
            
            bool success = apiClient.downloadAudio(filename, &audioBuffer, &audioSize);
            
            if(success) {
                // Audio downloaded - would save to SD card here
                // For now, just move to speaking state
                free(audioBuffer);
                stateManager.setState(STATE_SPEAKING, STATE_SPEAKING_TIMEOUT);
            } else {
                stateManager.handleError();
            }
        } else {
            stateManager.setState(STATE_SPEAKING, 5000);
        }
    }
}

void handleSpeakingState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("🔊 SPEAKING...");
        display.drawHappyEyes();
        
        // Extract command from AI response
        String response = apiClient.getLastResponse();
        currentCommand = apiClient.extractCommand(response);
        
        Serial.println("AI Response: " + response);
        Serial.println("Extracted command: " + currentCommand);
        
        // Play the TTS audio response via DFPlayer (SD card)
        dfplayer.playTTSResponse("response.mp3"); // Plays /mp3/0005.mp3
        delay(4000); // Wait for response to play (adjust based on response length)
        
        // Check if movement command present
        #if ENABLE_MOTORS
        if(currentCommand != "none" && currentCommand != "stop") {
            stateManager.setState(STATE_MOVING);
        } else {
            stateManager.returnToIdle();
        }
        #else
        stateManager.returnToIdle();
        #endif
    }
}

void handleMovingState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("🚗 EXECUTING MOVEMENT: " + currentCommand);
        display.drawExcitedEyes();
        executingCommand = true;
        
        // Execute command
        if(currentCommand == "forward") {
            // motors.moveForwardCommand();
        } else if(currentCommand == "backward") {
            // motors.moveBackwardCommand();
        } else if(currentCommand == "left") {
            // motors.turnLeftCommand();
        } else if(currentCommand == "right") {
            // motors.turnRightCommand();
        } else if(currentCommand == "turnaround") {
            // motors.turnAroundCommand();
        }
    }
    
    // Check if movement complete
    if(/* !motors.getIsMoving() && */ executingCommand) {
        Serial.println("✓ Movement complete");
        executingCommand = false;
        currentCommand = "none";
        stateManager.returnToIdle();
    }
}

void handleObstacleState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("⚠️ OBSTACLE HANDLING");
        display.drawSurprisedEyes();
        // motors.stop();
        
        // Decide avoidance action
        /*
        String direction = ultrasonic.getAvoidanceDirection();
        Serial.println("Avoidance: " + direction);
        
        if(direction == "left") {
            motors.turnLeft(MOTOR_TURN_SPEED, 500);
        } else if(direction == "right") {
            motors.turnRight(MOTOR_TURN_SPEED, 500);
        } else if(direction == "back") {
            motors.backward(MOTOR_REVERSE_SPEED, 800);
        }
        */
    }
    
    // Check if clear to continue
    if(/* ultrasonic.isSafeToMoveForward() */ true) {
        stateManager.returnToIdle();
    }
}

void handleLowBatteryState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("🔋 LOW BATTERY MODE");
        display.drawSleepyEyes();
        display.showText("LOW BAT", 2);
        // motors.stop();
        powerMonitor.enterLowPowerMode();
    }
}

void handleErrorState() {
    if(stateManager.hasStateChanged()) {
        Serial.println("❌ ERROR STATE");
        display.drawSadEyes();
        // motors.stop();
        dfplayer.playError(); // 🚨 Play error alert sound
        display.showErrorAnimation();
    }
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

void printWelcomeBanner() {
    Serial.println("\n\n");
    Serial.println("╔═══════════════════════════════════════════════════════════════╗");
    Serial.println("║                                                               ║");
    Serial.println("║               CHATGPT AI ROBOT v1.0.0                         ║");
    Serial.println("║          Voice-Controlled Autonomous Robot                    ║");
    Serial.println("║                                                               ║");
    Serial.println("║  Hardware: ESP32-S3-N16R8                                     ║");
    Serial.println("║  Features: Voice Control, AI Chat, Obstacle Avoidance        ║");
    Serial.println("║                                                               ║");
    Serial.println("╚═══════════════════════════════════════════════════════════════╝");
}

void printSystemStatus() {
    Serial.println("\n📊 SYSTEM STATUS:");
    Serial.println("════════════════════════════════════════");
    
    Serial.print("✓ Firmware: v");
    Serial.println(FIRMWARE_VERSION);
    
    Serial.print("✓ Battery: ");
    Serial.print(powerMonitor.getPercentage());
    Serial.print("% (");
    Serial.print(powerMonitor.getVoltage(), 2);
    Serial.println("V)");
    
    Serial.print("✓ WiFi: ");
    Serial.println(wifiManager.getIsConnected() ? "Connected ✓" : "Offline ✗");
    
    if(wifiManager.getIsConnected()) {
        Serial.print("  IP: ");
        Serial.println(wifiManager.getLocalIP());
    }
    
    Serial.print("✓ OLED: ");
    Serial.println(display.isInitialized() ? "OK" : "Failed");
    
    Serial.print("✓ Microphone: ");
    Serial.println(microphone.getIsInitialized() ? "OK" : "Failed");
    
    Serial.print("✓ Speaker: ");
    Serial.println(dfplayer.hasSDCard() ? "Ready" : "No SD card");
    
    Serial.println("════════════════════════════════════════\n");
}

void printInstructions() {
    Serial.println("📖 INSTRUCTIONS:");
    Serial.println("════════════════════════════════════════");
    Serial.println("1. 👏 Clap twice quickly to wake robot");
    Serial.println("2. 🎤 Speak your command clearly");
    Serial.println("3. 🤖 Robot will respond and execute");
    Serial.println();
    Serial.println("Example commands:");
    Serial.println("  • \"Move forward\"");
    Serial.println("  • \"Turn left\"");
    Serial.println("  • \"Go back\"");
    Serial.println("  • \"Stop\"");
    Serial.println("════════════════════════════════════════\n");
    Serial.println("🤖 Robot ready! Waiting for wake word...\n");
}

void blinkBuiltinLED(int times) {
    // ESP32-S3 doesn't have built-in LED on most boards
    // This is just a placeholder
    for(int i = 0; i < times; i++) {
        delay(200);
    }
}

// ============================================================================
// END OF MAIN FILE
// ============================================================================