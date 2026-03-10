/*
 * PIN_CONFIG.H
 * GPIO Pin Definitions for ESP32-S3-N16R8
 * 
 * This file contains all hardware pin mappings for the ChatGPT AI Robot.
 * Pins are organized by module for easy reference and maintenance.
 * 
 * IMPORTANT: These pins match your actual hardware wiring!
 * Do not change unless you physically rewire components.
 */

#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// ============================================================================
// I2C BUS - OLED Displays (Shared bus, different addresses)
// ============================================================================
#define I2C_SDA_PIN         8    // Data line for both OLEDs
#define I2C_SCL_PIN         9    // Clock line for both OLEDs
#define OLED_LEFT_ADDR      0x3C // Left eye OLED address
#define OLED_RIGHT_ADDR     0x3D // Right eye OLED address (modified)

// ============================================================================
// L298N MOTOR DRIVER - DC Motors Control
// ============================================================================
// Left Motor Control
#define MOTOR_LEFT_IN1      4    // Direction control 1
#define MOTOR_LEFT_IN2      5    // Direction control 2
#define MOTOR_LEFT_ENA      13   // PWM speed control (0-255)

// Right Motor Control
#define MOTOR_RIGHT_IN3     6    // Direction control 1
#define MOTOR_RIGHT_IN4     7    // Direction control 2
#define MOTOR_RIGHT_ENB     15   // PWM speed control (0-255)

// ============================================================================
// HC-SR04 ULTRASONIC SENSORS - Obstacle Detection (3 sensors)
// ============================================================================
// Front-Right Sensor
#define ULTRA_FR_TRIG       12   // Trigger pin (sends pulse)
#define ULTRA_FR_ECHO       21   // Echo pin (receives pulse) - USE VOLTAGE DIVIDER!

// Front-Left Sensor
#define ULTRA_FL_TRIG       14   // Trigger pin
#define ULTRA_FL_ECHO       18   // Echo pin - MOVED (was 19/USB)

// Back Sensor
#define ULTRA_BACK_TRIG     11   // Trigger pin
#define ULTRA_BACK_ECHO     45   // Echo pin - MOVED (was 20/USB)

// ⚠️ CRITICAL: Echo pins output 5V but ESP32 is 3.3V tolerant!
// Use voltage divider: Echo → 20kΩ → ESP32 GPIO → 10kΩ → GND

// ============================================================================
// DFPLAYER MINI - MP3 Audio Playback Module
// ============================================================================
#define DFPLAYER_RX         16   // ESP32 TX → DFPlayer RX (use 1kΩ resistor!)
#define DFPLAYER_TX         17   // ESP32 RX ← DFPlayer TX

// ⚠️ NOTE: DFPlayer RX pin needs 1kΩ resistor to protect from 3.3V logic

// ============================================================================
// INMP441 I2S MICROPHONE - Digital Audio Capture
// ============================================================================
#define I2S_WS_PIN          40   // Word Select (LRCLK) - Left/Right channel
#define I2S_SD_PIN          41   // Serial Data (DATA) - Audio data
#define I2S_SCK_PIN         42   // Serial Clock (BCLK) - Bit clock

// ⚠️ CRITICAL: INMP441 operates at 3.3V ONLY - connect VDD to ESP32 3V3 pin!

// ============================================================================
// KY-038 SOUND SENSOR - Clap/Wake Detection
// ============================================================================
#define SOUND_SENSOR_PIN    10   // Digital output (HIGH when sound detected)

// Note: Adjust sensitivity using onboard potentiometer

// ============================================================================
// FUTURE EXPANSION PINS (Reserved for buttons/switches)
// ============================================================================
#define BUTTON_MODE_PIN     -1   // Not yet implemented
#define BUTTON_RESET_PIN    -1   // Not yet implemented
#define EMERGENCY_STOP_PIN  -1   // Not yet implemented

// ============================================================================
// POWER MONITORING (Optional - for battery voltage reading)
// ============================================================================
#define BATTERY_ADC_PIN     1    // ADC pin for voltage divider from battery
// Note: Use voltage divider to scale battery voltage (3.0-4.2V) to 0-3.3V

// ============================================================================
// PIN VALIDATION MACROS
// ============================================================================
// Use these to verify pin assignments are valid ESP32-S3 GPIO pins

#define IS_VALID_GPIO(pin) ((pin) >= 0 && (pin) <= 48)
#define IS_PWM_CAPABLE(pin) ((pin) >= 0 && (pin) <= 48) // All GPIO can do PWM on ESP32-S3

// ============================================================================
// PIN CONFLICT CHECKER
// ============================================================================
// Available GPIO pins for future use (SAFE):
// GPIO 2, 3, 33, 34, 35, 37, 38, 39, 43, 44, 46, 47, 48
//
// 🚫 RESERVED PINS (DO NOT USE):
// GPIO 19, 20 (NATIVE USB)
// GPIO 26-37 (OCTAL SPI FLASH/PSRAM for N16R8)

#endif // PIN_CONFIG_H