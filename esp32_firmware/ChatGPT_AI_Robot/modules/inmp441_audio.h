/*
 * INMP441_AUDIO.H
 * I2S Microphone Audio Capture (INMP441)
 * 
 * Captures audio from INMP441 digital I2S microphone for speech recognition.
 * 
 * FEATURES:
 * - 16kHz sample rate (optimal for speech)
 * - 16-bit audio depth
 * - Voice Activity Detection (VAD)
 * - Automatic silence detection
 * - Noise gate filtering
 * - WAV file format output for server upload
 * 
 * RECORDING FLOW:
 * 1. Detect voice activity (sound above threshold)
 * 2. Start recording
 * 3. Capture audio samples
 * 4. Detect silence (end of speech)
 * 5. Stop recording
 * 6. Format as WAV file
 * 7. Ready for upload to server
 */

#ifndef INMP441_AUDIO_H
#define INMP441_AUDIO_H

#include <Arduino.h>
#include <driver/i2s.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// I2S MICROPHONE CLASS
// ============================================================================

class INMP441Microphone {
private:
    i2s_port_t i2sPort;
    bool isInitialized;
    bool isRecording;
    
    // Audio buffer
    int16_t* audioBuffer;
    size_t bufferSize;
    size_t samplesRecorded;
    
    // Voice Activity Detection
    unsigned long lastSoundTime;
    bool voiceDetected;
    int consecutiveSilentSamples;
    
    // WAV file header
    struct WAVHeader {
        // RIFF chunk
        char riff[4] = {'R', 'I', 'F', 'F'};
        uint32_t fileSize;
        char wave[4] = {'W', 'A', 'V', 'E'};
        
        // Format chunk
        char fmt[4] = {'f', 'm', 't', ' '};
        uint32_t fmtSize = 16;
        uint16_t audioFormat = 1; // PCM
        uint16_t numChannels = I2S_CHANNELS;
        uint32_t sampleRate = I2S_SAMPLE_RATE;
        uint32_t byteRate;
        uint16_t blockAlign;
        uint16_t bitsPerSample = I2S_BITS_PER_SAMPLE;
        
        // Data chunk
        char data[4] = {'d', 'a', 't', 'a'};
        uint32_t dataSize;
    } wavHeader;

public:
    // Constructor
    INMP441Microphone(i2s_port_t port = I2S_NUM_0) {
        i2sPort = port;
        isInitialized = false;
        isRecording = false;
        audioBuffer = nullptr;
        bufferSize = 0;
        samplesRecorded = 0;
        lastSoundTime = 0;
        voiceDetected = false;
        consecutiveSilentSamples = 0;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    bool begin() {
        Serial.println("[AUDIO] Initializing INMP441 microphone...");

        // ── Allocate audio buffer ──────────────────────────────────────────
        bufferSize = RECORD_BUFFER_SIZE * RECORD_DURATION_SEC; // 80000 samples
        size_t bytesNeeded = bufferSize * sizeof(int16_t);     // 160000 bytes
        Serial.printf("[AUDIO] Buffer needed: %u bytes (%.1fKB)\n",
                      bytesNeeded, bytesNeeded / 1024.0f);

        // Prefer PSRAM (ESP32-S3-N16R8 has 8MB)
        if(ESP.getPsramSize() > 0) {
            audioBuffer = (int16_t*) ps_malloc(bytesNeeded);
            if(audioBuffer) Serial.println("[AUDIO] Buffer in PSRAM ✓");
        }
        // Fallback: use internal heap with smaller buffer
        if(audioBuffer == nullptr) {
            bufferSize  = 16000 * 2; // 2 seconds instead of 5
            bytesNeeded = bufferSize * sizeof(int16_t);
            audioBuffer = (int16_t*) malloc(bytesNeeded);
            if(audioBuffer) Serial.printf("[AUDIO] Buffer in heap (reduced to %uB) ✓\n", bytesNeeded);
        }
        if(audioBuffer == nullptr) {
            Serial.printf("[AUDIO] FAILED to alloc buffer! Free heap: %u\n", ESP.getFreeHeap());
            return false;
        }

        // ── I2S Configuration (ESP32 Arduino 3.x compatible) ──────────────
        Serial.println("[AUDIO] Installing I2S driver...");
        i2s_config_t i2s_config = {
            .mode                 = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
            .sample_rate          = I2S_SAMPLE_RATE,
            .bits_per_sample      = I2S_BITS_PER_SAMPLE_16BIT,
            .channel_format       = I2S_CHANNEL_FMT_ONLY_LEFT,
            .communication_format = I2S_COMM_FORMAT_STAND_I2S,
            .intr_alloc_flags     = ESP_INTR_FLAG_LEVEL1,
            .dma_buf_count        = I2S_DMA_BUFFERS,
            .dma_buf_len          = I2S_DMA_BUFFER_SIZE,
            .use_apll             = false,
            .tx_desc_auto_clear   = false,
            .fixed_mclk           = 0,
            .mclk_multiple        = (i2s_mclk_multiple_t)256,
            .bits_per_chan         = (i2s_bits_per_chan_t)16
        };

        i2s_pin_config_t pin_config = {
            .mck_io_num   = I2S_PIN_NO_CHANGE, // INMP441 has no MCLK
            .bck_io_num   = I2S_SCK_PIN,       // GPIO 42
            .ws_io_num    = I2S_WS_PIN,        // GPIO 40
            .data_out_num = I2S_PIN_NO_CHANGE,
            .data_in_num  = I2S_SD_PIN         // GPIO 41
        };

        Serial.printf("[AUDIO] Pins → WS:%d  SCK:%d  SD:%d\n",
                      I2S_WS_PIN, I2S_SCK_PIN, I2S_SD_PIN);

        esp_err_t err = i2s_driver_install(i2sPort, &i2s_config, 0, NULL);
        if(err != ESP_OK) {
            Serial.printf("[AUDIO] ❌ I2S driver install FAILED: 0x%x\n", err);
            free(audioBuffer); audioBuffer = nullptr;
            return false;
        }
        Serial.println("[AUDIO] ✓ I2S driver installed");

        err = i2s_set_pin(i2sPort, &pin_config);
        if(err != ESP_OK) {
            Serial.printf("[AUDIO] ❌ I2S pin config FAILED: 0x%x\n", err);
            i2s_driver_uninstall(i2sPort);
            free(audioBuffer); audioBuffer = nullptr;
            return false;
        }
        Serial.println("[AUDIO] ✓ I2S pins set");

        isInitialized = true;
        Serial.printf("[AUDIO] ✓ Mic ready! Rate:%dHz  Buffer:%u samples\n",
                      I2S_SAMPLE_RATE, bufferSize);
        return true;
    }

    // ========================================================================
    // RECORDING CONTROL
    // ========================================================================

    void startRecording() {
        if(!isInitialized) return;
        
        Serial.println("[AUDIO] 🎤 Recording started");
        
        samplesRecorded = 0;
        isRecording = true;
        voiceDetected = false;
        consecutiveSilentSamples = 0;
        lastSoundTime = millis();
        
        // Clear buffer
        memset(audioBuffer, 0, bufferSize * sizeof(int16_t));
        
        // Clear I2S DMA buffer
        i2s_zero_dma_buffer(i2sPort);
    }

    void stopRecording() {
        if(!isRecording) return;
        
        isRecording = false;
        
        Serial.println("[AUDIO] ⏹️ Recording stopped");
        Serial.printf("  Samples recorded: %d\n", samplesRecorded);
        Serial.printf("  Duration: %.2f seconds\n", samplesRecorded / (float)I2S_SAMPLE_RATE);
    }

    // ========================================================================
    // AUDIO CAPTURE
    // ========================================================================

    bool captureAudio() {
        if(!isRecording || samplesRecorded >= bufferSize) {
            return false;
        }
        
        size_t bytesRead = 0;
        int16_t samples[128];
        
        // Read from I2S
        i2s_read(i2sPort, samples, sizeof(samples), &bytesRead, portMAX_DELAY);
        
        size_t samplesRead = bytesRead / sizeof(int16_t);
        
        // Process samples
        for(size_t i = 0; i < samplesRead && samplesRecorded < bufferSize; i++) {
            int16_t sample = samples[i];
            
            // Apply noise gate
            if(ENABLE_NOISE_GATE) {
                if(abs(sample) < NOISE_GATE_THRESHOLD) {
                    sample = 0;
                }
            }
            
            audioBuffer[samplesRecorded++] = sample;
            
            // Voice Activity Detection
            if(abs(sample) > AUDIO_THRESHOLD) {
                voiceDetected = true;
                lastSoundTime = millis();
                consecutiveSilentSamples = 0;
            } else {
                consecutiveSilentSamples++;
            }
        }
        
        return true;
    }

    // ========================================================================
    // SILENCE DETECTION
    // ========================================================================

    bool isSilent() {
        if(!voiceDetected) return true;
        
        unsigned long silenceDuration = millis() - lastSoundTime;
        return silenceDuration > SILENCE_TIMEOUT_MS;
    }

    bool hasVoiceActivity() {
        return voiceDetected;
    }

    // ========================================================================
    // WAV FILE GENERATION
    // ========================================================================

    uint8_t* getWAVData(size_t* size) {
        if(samplesRecorded == 0) {
            *size = 0;
            return nullptr;
        }
        
        // Prepare WAV header
        wavHeader.dataSize = samplesRecorded * sizeof(int16_t);
        wavHeader.fileSize = 36 + wavHeader.dataSize;
        wavHeader.byteRate = I2S_SAMPLE_RATE * I2S_CHANNELS * (I2S_BITS_PER_SAMPLE / 8);
        wavHeader.blockAlign = I2S_CHANNELS * (I2S_BITS_PER_SAMPLE / 8);
        
        // Calculate total size
        size_t totalSize = sizeof(WAVHeader) + wavHeader.dataSize;
        
        // Allocate buffer
        uint8_t* wavData = (uint8_t*)malloc(totalSize);
        if(wavData == nullptr) {
            Serial.println("[AUDIO] ❌ Failed to allocate WAV buffer!");
            *size = 0;
            return nullptr;
        }
        
        // Copy header
        memcpy(wavData, &wavHeader, sizeof(WAVHeader));
        
        // Copy audio data
        memcpy(wavData + sizeof(WAVHeader), audioBuffer, wavHeader.dataSize);
        
        *size = totalSize;
        
        Serial.printf("[AUDIO] WAV file created: %d bytes\n", totalSize);
        
        return wavData;
    }

    // ========================================================================
    // STATUS GETTERS
    // ========================================================================

    bool getIsRecording() { return isRecording; }
    bool getIsInitialized() { return isInitialized; }
    size_t getSamplesRecorded() { return samplesRecorded; }
    float getRecordingDuration() { return samplesRecorded / (float)I2S_SAMPLE_RATE; }
    
    // Get audio level (for visualization)
    int getAudioLevel() {
        if(samplesRecorded == 0) return 0;
        
        // Calculate average absolute value of last 100 samples
        int sum = 0;
        int count = min(100, (int)samplesRecorded);
        
        for(int i = samplesRecorded - count; i < samplesRecorded; i++) {
            sum += abs(audioBuffer[i]);
        }
        
        return sum / count;
    }

    // ========================================================================
    // DIAGNOSTICS
    // ========================================================================

    void printStatus() {
        Serial.println("\n[AUDIO] Microphone Status:");
        Serial.print("  Initialized: ");
        Serial.println(isInitialized ? "Yes" : "No");
        Serial.print("  Recording: ");
        Serial.println(isRecording ? "Yes" : "No");
        Serial.print("  Samples: ");
        Serial.print(samplesRecorded);
        Serial.print(" / ");
        Serial.println(bufferSize);
        Serial.print("  Duration: ");
        Serial.print(getRecordingDuration(), 2);
        Serial.println(" seconds");
        Serial.print("  Voice Detected: ");
        Serial.println(voiceDetected ? "Yes" : "No");
        Serial.print("  Audio Level: ");
        Serial.println(getAudioLevel());
    }

    // Test microphone
    void test(int duration = 5) {
        Serial.printf("[AUDIO] Testing microphone for %d seconds...\n", duration);
        
        startRecording();
        unsigned long startTime = millis();
        
        while(millis() - startTime < duration * 1000) {
            captureAudio();
            
            if(millis() % 500 == 0) {
                Serial.print(".");
            }
        }
        
        stopRecording();
        Serial.println("\n[AUDIO] Test complete");
        printStatus();
    }

    // ========================================================================
    // CLEANUP
    // ========================================================================

    ~INMP441Microphone() {
        if(audioBuffer != nullptr) {
            free(audioBuffer);
        }
        if(isInitialized) {
            i2s_driver_uninstall(i2sPort);
        }
    }
};

#endif // INMP441_AUDIO_H