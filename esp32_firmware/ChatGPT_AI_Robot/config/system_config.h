/*
 * SYSTEM_CONFIG.H
 * System-wide Configuration Parameters
 * 
 * This file contains all operational parameters for the robot:
 * - Motor speeds and movement settings
 * - Ultrasonic sensor thresholds
 * - Audio settings (microphone, speaker)
 * - Display settings (OLED animations)
 * - AI response settings
 * - System timing and delays
 * 
 * Tune these values to optimize robot behavior!
 */

#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

// ============================================================================
// FIRMWARE VERSION & BUILD INFO
// ============================================================================
#define FIRMWARE_VERSION        "1.0.0"
#define BUILD_DATE              __DATE__
#define BUILD_TIME              __TIME__
#define ROBOT_NAME              "ChatGPT AI Robot"

// ============================================================================
// SERIAL COMMUNICATION SETTINGS
// ============================================================================
#define SERIAL_BAUD_RATE        115200      // USB Serial speed
#define SERIAL_TIMEOUT_MS       1000        // Serial read timeout
#define ENABLE_SERIAL_DEBUG     true        // Enable debug messages
#define ENABLE_VERBOSE_LOGGING  false       // Extra detailed logs (can slow system)

// ============================================================================
// SYSTEM ENABLE/DISABLE FLAGS (Voice-Only Mode)
// ============================================================================
#define ENABLE_MOTORS           false       // Set to false to disable motors
#define ENABLE_ULTRASONIC       false       // Set to false to disable sensors
#define ENABLE_VOICE_MODE       true        // Keep true for AI talking features

// ============================================================================
// MOTOR CONTROL SETTINGS
// ============================================================================
// Speed Settings (0-255 PWM values)
#define MOTOR_SPEED_STOP        0           // Motors off
#define MOTOR_SPEED_SLOW        100         // Slow speed (cautious movement)
#define MOTOR_SPEED_MEDIUM      180         // Normal operating speed
#define MOTOR_SPEED_FAST        255         // Maximum speed

#define MOTOR_DEFAULT_SPEED     MOTOR_SPEED_MEDIUM  // Default movement speed
#define MOTOR_TURN_SPEED        150         // Speed when turning in place
#define MOTOR_REVERSE_SPEED     140         // Speed when moving backward

// Movement Duration Settings (milliseconds)
#define MOVE_FORWARD_TIME       1000        // How long to move forward per command
#define MOVE_BACKWARD_TIME      800         // How long to move backward
#define TURN_LEFT_TIME          500         // Time to turn 90° left
#define TURN_RIGHT_TIME         500         // Time to turn 90° right
#define TURN_AROUND_TIME        1000        // Time to turn 180°

// Motor Calibration (if one motor is faster, adjust these)
#define MOTOR_LEFT_MULTIPLIER   1.0         // Speed correction for left motor
#define MOTOR_RIGHT_MULTIPLIER  1.0         // Speed correction for right motor

// Safety Settings
#define MOTOR_SOFT_START        true        // Gradually ramp up speed
#define MOTOR_SOFT_START_TIME   200         // Ramp up duration (ms)
#define MOTOR_BRAKE_ON_STOP     true        // Active braking vs coast to stop

// ============================================================================
// ULTRASONIC SENSOR SETTINGS
// ============================================================================
// Distance Thresholds (centimeters)
#define OBSTACLE_DISTANCE_CRITICAL  15      // Emergency stop distance
#define OBSTACLE_DISTANCE_CLOSE     30      // Slow down distance
#define OBSTACLE_DISTANCE_MEDIUM    50      // Warning distance
#define OBSTACLE_DISTANCE_FAR       100     // Detection range limit

// Sensor Timing
#define ULTRASONIC_TRIGGER_US   10          // Trigger pulse duration (microseconds)
#define ULTRASONIC_TIMEOUT_US   30000       // Max wait for echo (30ms = ~5m range)
#define ULTRASONIC_SAMPLE_DELAY 50          // Delay between sensor readings (ms)

// Multi-sensor Logic
#define REQUIRE_BOTH_FRONT      true        // Both front sensors must detect obstacle
#define SENSOR_CONFIDENCE_COUNT 2           // Consecutive readings before action

// Obstacle Response Behavior
#define AUTO_AVOID_OBSTACLES    true        // Automatically navigate around obstacles
#define STOP_ON_OBSTACLE        true        // Stop movement when obstacle detected
#define BACKUP_ON_OBSTACLE      true        // Reverse when too close

// ============================================================================
// OLED DISPLAY SETTINGS
// ============================================================================
// Display Hardware
#define OLED_WIDTH              128         // Display width in pixels
#define OLED_HEIGHT             64          // Display height in pixels
#define OLED_RESET_PIN          -1          // No reset pin (using I2C reset)

// Display Refresh & Animation
#define DISPLAY_UPDATE_MS       50          // Update display every 50ms (20 FPS)
#define ANIMATION_FRAME_DELAY   100         // Delay between animation frames (ms)
#define BLINK_DURATION          200         // How long eyes stay closed during blink
#define BLINK_INTERVAL_MIN      3000        // Minimum time between blinks
#define BLINK_INTERVAL_MAX      7000        // Maximum time between blinks

// Display Brightness & Contrast
#define OLED_BRIGHTNESS         255         // 0-255 (255 = full brightness)
#define OLED_CONTRAST           127         // 0-255 (127 = default contrast)

// Text Display Settings
#define TEXT_SIZE_SMALL         1           // Small text for status info
#define TEXT_SIZE_MEDIUM        2           // Medium text for messages
#define TEXT_SIZE_LARGE         3           // Large text for important info

// Display Features
#define SHOW_STARTUP_LOGO       true        // Show robot name on startup
#define SHOW_STATUS_INFO        true        // Show WiFi/battery status
#define SHOW_ANIMATIONS         true        // Enable eye animations
#define MIRROR_RIGHT_EYE        true        // Mirror left eye to right (symmetrical)

// ============================================================================
// AUDIO - MICROPHONE SETTINGS (INMP441 I2S)
// ============================================================================
// I2S Configuration
#define I2S_SAMPLE_RATE         16000       // 16kHz (optimal for speech recognition)
#define I2S_BITS_PER_SAMPLE     16          // 16-bit audio depth
#define I2S_CHANNELS            1           // Mono audio (1 channel)
#define I2S_DMA_BUFFERS         8           // Number of DMA buffers
#define I2S_DMA_BUFFER_SIZE     512         // Size of each buffer (bytes)

// Recording Settings
#define RECORD_DURATION_SEC     5           // Maximum recording length
#define RECORD_BUFFER_SIZE      16000       // Samples to buffer (1 second at 16kHz)
#define AUDIO_THRESHOLD         500         // Minimum amplitude to detect speech
#define SILENCE_TIMEOUT_MS      2000        // Stop recording after 2s of silence

// Audio Quality
#define ENABLE_NOISE_GATE       true        // Filter out background noise
#define NOISE_GATE_THRESHOLD    300         // Ignore sounds below this level
#define ENABLE_AGC              false       // Automatic Gain Control (can cause artifacts)

// ============================================================================
// AUDIO - SPEAKER SETTINGS (DFPlayer Mini)
// ============================================================================
// DFPlayer Configuration
#define DFPLAYER_BAUD_RATE      9600        // DFPlayer communication speed
#define DFPLAYER_TIMEOUT_MS     3000        // Wait time for DFPlayer responses
#define DFPLAYER_VOLUME         20          // Volume level (0-30, 20 = good balance)
#define DFPLAYER_EQ             0           // Equalizer (0=Normal, 1=Pop, 2=Rock, etc.)

// Audio Playback Settings
#define AUDIO_FORMAT            "mp3"       // File format from server
#define MAX_AUDIO_FILE_SIZE     500000      // 500KB max file size
#define ENABLE_SPEAKER          true        // Enable audio output
#define PRELOAD_AUDIO           false       // Download before playing (slower but smoother)

// Audio Feedback
#define PLAY_STARTUP_SOUND      false       // Play sound on boot (no SD card yet)
#define PLAY_COMMAND_CONFIRM    false       // Beep when command received
#define PLAY_ERROR_SOUND        false       // Alert sound on errors

// ============================================================================
// SOUND SENSOR SETTINGS (KY-038)
// ============================================================================
// Wake Word Detection
#define ENABLE_WAKE_WORD        true        // Require wake word before listening
#define WAKE_PATTERN_CLAPS      2           // Number of claps to wake (double-clap)
#define CLAP_TIMEOUT_MS         800         // Max time between claps (ms)
#define CLAP_COOLDOWN_MS        500         // Ignore claps right after wake

// Sound Detection Sensitivity
#define SOUND_DEBOUNCE_MS       50          // Ignore rapid triggers (debounce)
#define SOUND_ACTIVE_HIGH       true        // Sensor outputs HIGH when sound detected

// ============================================================================
// AI & SPEECH PROCESSING SETTINGS
// ============================================================================
// Speech Recognition (Whisper API)
#define WHISPER_LANGUAGE        "en"        // Language code (en, es, fr, de, etc.)
#define WHISPER_MODEL           "whisper-1" // OpenAI Whisper model
#define ENABLE_TRANSLATION      false       // Translate to English if different language

// ChatGPT Settings
#define CHATGPT_MODEL           "gpt-4"     // AI model (gpt-4, gpt-3.5-turbo)
#define CHATGPT_MAX_TOKENS      150         // Maximum response length
#define CHATGPT_TEMPERATURE     0.7         // Creativity (0.0-1.0, higher = more creative)
#define CHATGPT_SYSTEM_PROMPT   "You are a helpful robot assistant. Keep responses concise and friendly."

// Text-to-Speech (TTS)
#define TTS_VOICE               "alloy"     // Voice selection (alloy, echo, fable, onyx, nova, shimmer)
#define TTS_SPEED               1.0         // Speech speed (0.25-4.0)
#define TTS_FORMAT              "mp3"       // Audio format

// Response Timing
#define API_REQUEST_TIMEOUT     30000       // 30 seconds max wait for AI response
#define MIN_RESPONSE_LENGTH     5           // Minimum characters for valid response

// ============================================================================
// ROBOT STATE MACHINE SETTINGS
// ============================================================================
// State Durations (milliseconds)
#define STATE_IDLE_TIMEOUT      300000      // Return to idle after 5 minutes
#define STATE_LISTENING_TIMEOUT 10000       // Stop listening after 10 seconds
#define STATE_THINKING_TIMEOUT  35000       // Timeout waiting for AI response
#define STATE_SPEAKING_TIMEOUT  60000       // Maximum speaking duration

// State Behavior
#define AUTO_RETURN_IDLE        true        // Automatically return to idle state
#define ALLOW_INTERRUPT         false       // Can interrupt speaking with new command

// ============================================================================
// TASK SCHEDULER SETTINGS (Non-blocking timing)
// ============================================================================
#define TASK_SENSOR_CHECK       100         // Check sensors every 100ms
#define TASK_DISPLAY_UPDATE     50          // Update display every 50ms
#define TASK_WIFI_CHECK         10000       // Check WiFi every 10 seconds
#define TASK_BATTERY_CHECK      30000       // Check battery every 30 seconds
#define TASK_HEARTBEAT          1000        // System heartbeat every 1 second

// ============================================================================
// POWER MANAGEMENT SETTINGS
// ============================================================================
// Battery Monitoring
// Battery Calibration (Adjust this based on actual measured voltage)
// Formula: Measured Voltage / Reported Voltage = Calibration Factor
// Example: 5.8V / 3.48V = 1.666
#define BATTERY_CALIBRATION     1.666       // Default adjustment factor
#define BATTERY_MIN_VOLTAGE     3.2         // Shutdown voltage (protect battery)
#define BATTERY_LOW_VOLTAGE     3.4         // Low battery warning
#define BATTERY_FULL_VOLTAGE    4.2         // Fully charged voltage
#define BATTERY_CHECK_INTERVAL  30000       // Check every 30 seconds

// Power Saving
#define ENABLE_SLEEP_MODE       false       // Deep sleep when idle (experimental)
#define SLEEP_AFTER_IDLE_MS     600000      // Sleep after 10 minutes idle
#define LOW_POWER_MODE          false       // Reduce clock speed to save power

// Voltage Divider Calculation (for ADC reading)
#define VOLTAGE_DIVIDER_R1      10000       // Resistor from battery to ADC (10kΩ)
#define VOLTAGE_DIVIDER_R2      10000       // Resistor from ADC to ground (10kΩ)
#define ADC_REFERENCE_VOLTAGE   3.3         // ESP32-S3 ADC reference (3.3V)
#define ADC_RESOLUTION          4096        // 12-bit ADC (0-4095)

// ============================================================================
// SAFETY & EMERGENCY SETTINGS
// ============================================================================
#define ENABLE_WATCHDOG         false       // Hardware watchdog timer (can cause reboots)
#define WATCHDOG_TIMEOUT_SEC    8           // Watchdog timeout duration
#define EMERGENCY_STOP_ENABLED  true        // Enable emergency stop functionality
#define OVERHEAT_PROTECTION     false       // Monitor CPU temperature (not implemented)

// ============================================================================
// DEBUG & DEVELOPMENT SETTINGS
// ============================================================================
#define DEBUG_MODE              true        // Enable all debug features
#define DEBUG_MOTORS            false       // Print motor commands
#define DEBUG_SENSORS           false       // Print sensor readings
#define DEBUG_AUDIO             false       // Print audio buffer info
#define DEBUG_NETWORK           true        // Print network activity
#define DEBUG_STATE_CHANGES     true        // Print state transitions

// Performance Monitoring
#define MONITOR_LOOP_TIME       false       // Track main loop execution time
#define MONITOR_MEMORY_USAGE    false       // Track RAM usage
#define LOG_TO_SD_CARD          false       // Save logs to SD card (not implemented)

// ============================================================================
// HELPER MACROS
// ============================================================================
// Convert milliseconds to microseconds
#define MS_TO_US(ms) ((ms) * 1000)

// Convert seconds to milliseconds
#define SEC_TO_MS(sec) ((sec) * 1000)

// Constrain value between min and max
#define CONSTRAIN(val, min, max) ((val) < (min) ? (min) : ((val) > (max) ? (max) : (val)))

// Map value from one range to another
#define MAP_VALUE(x, in_min, in_max, out_min, out_max) \
    (((x) - (in_min)) * ((out_max) - (out_min)) / ((in_max) - (in_min)) + (out_min))

#endif // SYSTEM_CONFIG_H