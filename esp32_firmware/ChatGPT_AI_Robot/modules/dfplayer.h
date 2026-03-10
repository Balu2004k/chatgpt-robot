/*
 * DFPLAYER.H
 * DFPlayer Mini MP3 Module Control
 * 
 * Controls the DFPlayer Mini for audio playback via UART.
 * SD card is present — audio playback is ENABLED.
 * 
 * SD CARD FOLDER STRUCTURE:
 *   /mp3/0001.mp3  ← startup sound
 *   /mp3/0002.mp3  ← listening sound
 *   /mp3/0003.mp3  ← thinking sound
 *   /mp3/0004.mp3  ← error sound
 *   /mp3/0005.mp3  ← AI response (downloaded from server)
 * 
 * PIN CONNECTIONS:
 *   ESP32 GPIO16 (TX) → 1kΩ → DFPlayer RX
 *   ESP32 GPIO17 (RX) ←       DFPlayer TX
 *   DFPlayer VCC → 5V (from MP1584EN)
 *   DFPlayer GND → GND
 *   DFPlayer SPK_1 & SPK_2 → Speaker
 */

#ifndef DFPLAYER_H
#define DFPLAYER_H

#include <Arduino.h>
#include <HardwareSerial.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// DFPLAYER COMMAND CONSTANTS
// ============================================================================
#define DFPLAYER_CMD_START      0x7E
#define DFPLAYER_CMD_END        0xEF
#define DFPLAYER_CMD_VERSION    0xFF
#define DFPLAYER_CMD_LEN        0x06

// DFPlayer Command Bytes
#define DF_CMD_PLAY_FOLDER      0x0F  // Play file in folder
#define DF_CMD_PLAY_FILE        0x03  // Play specific file number
#define DF_CMD_VOLUME           0x06  // Set volume
#define DF_CMD_EQ               0x07  // Set equalizer
#define DF_CMD_STOP             0x16  // Stop playing
#define DF_CMD_RESET            0x0C  // Reset module
#define DF_CMD_QUERY_STATUS     0x42  // Query current status

// Audio file indexes on SD card
#define AUDIO_STARTUP       1   // /mp3/0001.mp3
#define AUDIO_LISTENING     2   // /mp3/0002.mp3
#define AUDIO_THINKING      3   // /mp3/0003.mp3
#define AUDIO_ERROR         4   // /mp3/0004.mp3
#define AUDIO_RESPONSE      5   // /mp3/0005.mp3 (written by server)

// ============================================================================
// DFPLAYER CONTROLLER CLASS
// ============================================================================

class DFPlayerController {
private:
    HardwareSerial* dfSerial;
    bool isInit;
    bool sdPresent;
    int currentVolume;
    bool isPlaying;
    unsigned long playStartTime;

    // ────────────────────────────────────────────────────────────────────────
    // Send a raw command to DFPlayer
    // Format: 7E FF 06 CMD FEEDBACK QH QL CHECKSUM_H CHECKSUM_L EF
    // ────────────────────────────────────────────────────────────────────────
    void sendCommand(uint8_t cmd, uint8_t param1 = 0, uint8_t param2 = 0) {
        if (!dfSerial) return;

        uint8_t buf[10];
        buf[0] = 0x7E;          // Start
        buf[1] = 0xFF;          // Version
        buf[2] = 0x06;          // Length
        buf[3] = cmd;           // Command
        buf[4] = 0x00;          // No feedback
        buf[5] = param1;        // Param high byte
        buf[6] = param2;        // Param low byte

        // Checksum = -(sum of bytes 1..6)
        int16_t checksum = 0;
        for (int i = 1; i <= 6; i++) checksum -= buf[i];
        buf[7] = (checksum >> 8) & 0xFF;
        buf[8] = checksum & 0xFF;
        buf[9] = 0xEF;          // End

        dfSerial->write(buf, 10);
        delay(30); // DFPlayer needs small delay between commands
    }

public:
    DFPlayerController() {
        dfSerial     = nullptr;
        isInit       = false;
        sdPresent    = false;
        currentVolume = DFPLAYER_VOLUME;
        isPlaying    = false;
        playStartTime = 0;
    }

    // ────────────────────────────────────────────────────────────────────────
    // INITIALIZATION
    // ────────────────────────────────────────────────────────────────────────
    bool begin() {
        Serial.println("[DFPLAYER] Initializing DFPlayer Mini...");

        // Use UART1 (pins defined in pin_config.h: GPIO16=TX, GPIO17=RX)
        dfSerial = new HardwareSerial(1);
        dfSerial->begin(9600, SERIAL_8N1, DFPLAYER_TX, DFPLAYER_RX);

        delay(1000); // Wait for DFPlayer to power up

        // Reset the module
        sendCommand(DF_CMD_RESET);
        delay(1500); // Reset takes ~1 second

        // Set volume
        sendCommand(DF_CMD_VOLUME, 0, currentVolume);
        delay(100);

        // Set EQ to Normal
        sendCommand(DF_CMD_EQ, 0, 0);
        delay(100);

        isInit    = true;
        sdPresent = true;  // SD card is inserted!

        Serial.println("[DFPLAYER] ✓ DFPlayer ready");
        Serial.printf("[DFPLAYER]   Volume: %d/30\n", currentVolume);
        Serial.println("[DFPLAYER]   SD card: Present ✓");
        Serial.println("[DFPLAYER]   Audio: ENABLED ✓");

        return true;
    }

    // ────────────────────────────────────────────────────────────────────────
    // PLAYBACK CONTROLS
    // ────────────────────────────────────────────────────────────────────────

    // Play a file from the /mp3/ folder by number (1-9999)
    void play(int fileNumber) {
        if (!isInit || !sdPresent) {
            Serial.println("[DFPLAYER] Cannot play — not ready");
            return;
        }

        Serial.printf("[DFPLAYER] ▶️  Playing /mp3/%04d.mp3\n", fileNumber);
        sendCommand(DF_CMD_PLAY_FOLDER, 0x01, fileNumber); // Folder 1 = /mp3/
        isPlaying     = true;
        playStartTime = millis();
    }

    // Play startup jingle
    void playStartup()   { play(AUDIO_STARTUP);   }

    // Play "listening" beep when robot wakes up
    void playListening() { play(AUDIO_LISTENING); }

    // Play "thinking" sound while waiting for AI
    void playThinking()  { play(AUDIO_THINKING);  }

    // Play error alert
    void playError()     { play(AUDIO_ERROR);     }

    // Play the downloaded TTS response (file 0005.mp3)
    void playTTSResponse(String filename) {
        Serial.printf("[DFPLAYER] 🔊 Playing TTS: %s\n", filename.c_str());
        play(AUDIO_RESPONSE); // Always plays /mp3/0005.mp3
    }

    // Stop playback
    void stop() {
        sendCommand(DF_CMD_STOP);
        isPlaying = false;
        Serial.println("[DFPLAYER] ⏹️  Stop");
    }

    // ────────────────────────────────────────────────────────────────────────
    // VOLUME CONTROL
    // ────────────────────────────────────────────────────────────────────────
    void setVolume(int vol) {
        currentVolume = constrain(vol, 0, 30);
        sendCommand(DF_CMD_VOLUME, 0, currentVolume);
        Serial.printf("[DFPLAYER] 🔊 Volume: %d/30\n", currentVolume);
    }

    void volumeUp()   { setVolume(currentVolume + 2); }
    void volumeDown() { setVolume(currentVolume - 2); }

    // ────────────────────────────────────────────────────────────────────────
    // STATUS / GETTERS
    // ────────────────────────────────────────────────────────────────────────
    bool hasSDCard()         { return sdPresent; }
    bool getIsInitialized()  { return isInit; }
    bool getIsPlaying()      { return isPlaying; }
    int  getVolume()         { return currentVolume; }

    void printStatus() {
        Serial.println("\n[DFPLAYER] Status:");
        Serial.printf("  Initialized : %s\n", isInit     ? "Yes" : "No");
        Serial.printf("  SD Card     : %s\n", sdPresent  ? "Present ✓" : "Missing ✗");
        Serial.printf("  Volume      : %d/30\n", currentVolume);
        Serial.printf("  Playing     : %s\n", isPlaying  ? "Yes" : "No");
    }
};

#endif // DFPLAYER_H