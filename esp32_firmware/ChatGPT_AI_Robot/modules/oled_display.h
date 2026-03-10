/*
 * OLED_DISPLAY.H
 * Dual OLED Display Manager (Robot Eyes)
 * 
 * Controls two 1.3" SH1106 OLED displays as robot "eyes"
 * - Left eye: I2C address 0x3C
 * - Right eye: I2C address 0x3D
 * 
 * UPDATED: Uses Adafruit SH110X library
 */

#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// DISPLAY MANAGER CLASS
// ============================================================================

class OLEDDisplayManager {
private:
    Adafruit_SH1106G leftEye;
    Adafruit_SH1106G rightEye;
    
    bool displaysInitialized;
    unsigned long lastUpdateTime;
    unsigned long lastBlinkTime;
    bool isBlinking;
    unsigned long blinkStartTime;
    
    // Current expression
    String currentExpression;

public:
    OLEDDisplayManager() :
        leftEye(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN),
        rightEye(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN)
    {
        displaysInitialized = false;
        lastUpdateTime = 0;
        lastBlinkTime = 0;
        isBlinking = false;
        blinkStartTime = 0;
        currentExpression = "neutral";
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    bool begin() {
        Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
        Wire.setClock(400000); // 400kHz I2C fast mode
        
        Serial.println("[OLED] Initializing displays...");
        
        // Initialize left eye (0x3C)
        if(!leftEye.begin(OLED_LEFT_ADDR, true)) {
            Serial.println("[OLED] ❌ Left eye failed!");
            return false;
        }
        Serial.println("[OLED] ✓ Left eye OK (0x3C)");
        
        // Initialize right eye (0x3D)
        if(!rightEye.begin(OLED_RIGHT_ADDR, true)) {
            Serial.println("[OLED] ⚠️ Right eye failed (likely on same address) - content will mirror.");
            // We don't return false here so the system can still boot
        } else {
            Serial.println("[OLED] ✓ Right eye OK (0x3D)");
        }
        
        displaysInitialized = true;
        
        // Configure displays
        leftEye.setContrast(OLED_CONTRAST);
        rightEye.setContrast(OLED_CONTRAST);
        
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        leftEye.display();
        rightEye.display();
        
        // Show startup animation
        showStartupAnimation();
        
        return true;
    }

    // ========================================================================
    // DISPLAY UPDATE
    // ========================================================================

    void update() {
        if(!displaysInitialized) return;
        
        unsigned long currentTime = millis();
        
        // Handle blinking
        if(isBlinking) {
            if(currentTime - blinkStartTime >= BLINK_DURATION) {
                isBlinking = false;
                drawExpression(currentExpression);
            }
        }
        
        // Rate limiting
        if(currentTime - lastUpdateTime < DISPLAY_UPDATE_MS) {
            return;
        }
        lastUpdateTime = currentTime;
    }

    void clear() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        leftEye.display();
        rightEye.display();
    }

    // ========================================================================
    // EYE DRAWING FUNCTIONS
    // ========================================================================

    void drawNeutralEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw open circular eyes
        leftEye.fillCircle(64, 32, 20, SH110X_WHITE);
        leftEye.fillCircle(64, 32, 10, SH110X_BLACK); // Pupil
        
        rightEye.fillCircle(64, 32, 20, SH110X_WHITE);
        rightEye.fillCircle(64, 32, 10, SH110X_BLACK);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "neutral";
    }

    void drawHappyEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw happy arcs
        leftEye.fillCircle(64, 40, 25, SH110X_WHITE);
        leftEye.fillRect(0, 0, 128, 40, SH110X_BLACK);
        
        rightEye.fillCircle(64, 40, 25, SH110X_WHITE);
        rightEye.fillRect(0, 0, 128, 40, SH110X_BLACK);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "happy";
    }

    void drawSadEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw sad arcs (inverted happy)
        leftEye.fillCircle(64, 24, 25, SH110X_WHITE);
        leftEye.fillRect(0, 24, 128, 40, SH110X_BLACK);
        
        rightEye.fillCircle(64, 24, 25, SH110X_WHITE);
        rightEye.fillRect(0, 24, 128, 40, SH110X_BLACK);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "sad";
    }

    void drawThinkingEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw eyes looking up-right
        leftEye.fillCircle(70, 28, 20, SH110X_WHITE);
        leftEye.fillCircle(70, 28, 10, SH110X_BLACK);
        
        rightEye.fillCircle(70, 28, 20, SH110X_WHITE);
        rightEye.fillCircle(70, 28, 10, SH110X_BLACK);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "thinking";
    }

    void drawSurprisedEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw wide open circles
        leftEye.drawCircle(64, 32, 25, SH110X_WHITE);
        leftEye.drawCircle(64, 32, 24, SH110X_WHITE);
        leftEye.fillCircle(64, 32, 12, SH110X_WHITE);
        
        rightEye.drawCircle(64, 32, 25, SH110X_WHITE);
        rightEye.drawCircle(64, 32, 24, SH110X_WHITE);
        rightEye.fillCircle(64, 32, 12, SH110X_WHITE);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "surprised";
    }

    void drawAngryEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw angled eyebrows
        leftEye.fillTriangle(40, 20, 88, 10, 88, 20, SH110X_WHITE);
        leftEye.fillCircle(64, 38, 18, SH110X_WHITE);
        leftEye.fillCircle(64, 38, 8, SH110X_BLACK);
        
        rightEye.fillTriangle(40, 10, 88, 20, 40, 20, SH110X_WHITE);
        rightEye.fillCircle(64, 38, 18, SH110X_WHITE);
        rightEye.fillCircle(64, 38, 8, SH110X_BLACK);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "angry";
    }

    void drawSleepyEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw half-closed eyes
        leftEye.fillRect(44, 28, 40, 8, SH110X_WHITE);
        rightEye.fillRect(44, 28, 40, 8, SH110X_WHITE);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "sleepy";
    }

    void drawClosedEyes() {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        // Draw horizontal lines
        leftEye.drawLine(44, 32, 84, 32, SH110X_WHITE);
        leftEye.drawLine(44, 33, 84, 33, SH110X_WHITE);
        
        rightEye.drawLine(44, 32, 84, 32, SH110X_WHITE);
        rightEye.drawLine(44, 33, 84, 33, SH110X_WHITE);
        
        leftEye.display();
        rightEye.display();
        
        currentExpression = "closed";
    }

    void drawExcitedEyes() {
        // Just use happy for now
        drawHappyEyes();
    }

    // ========================================================================
    // EXPRESSION CONTROL
    // ========================================================================

    void drawExpression(String expression) {
        expression.toLowerCase();
        
        if(expression == "neutral" || expression == "idle") {
            drawNeutralEyes();
        } else if(expression == "happy" || expression == "smile") {
            drawHappyEyes();
        } else if(expression == "sad" || expression == "unhappy") {
            drawSadEyes();
        } else if(expression == "thinking" || expression == "loading") {
            drawThinkingEyes();
        } else if(expression == "surprised" || expression == "wow") {
            drawSurprisedEyes();
        } else if(expression == "angry" || expression == "mad") {
            drawAngryEyes();
        } else if(expression == "sleepy" || expression == "tired") {
            drawSleepyEyes();
        } else if(expression == "closed" || expression == "blink") {
            drawClosedEyes();
        } else {
            drawNeutralEyes();
        }
    }

    void blink() {
        drawClosedEyes();
        isBlinking = true;
        blinkStartTime = millis();
    }

    // ========================================================================
    // TEXT DISPLAY
    // ========================================================================

    void showText(String text, int textSize = 2) {
        leftEye.clearDisplay();
        rightEye.clearDisplay();
        
        leftEye.setTextSize(textSize);
        leftEye.setTextColor(SH110X_WHITE);
        leftEye.setCursor(10, 24);
        leftEye.println(text);
        
        rightEye.setTextSize(textSize);
        rightEye.setTextColor(SH110X_WHITE);
        rightEye.setCursor(10, 24);
        rightEye.println(text);
        
        leftEye.display();
        rightEye.display();
    }

    void showStatus(String status) {
        clear();
        
        leftEye.setTextSize(1);
        leftEye.setTextColor(SH110X_WHITE);
        leftEye.setCursor(0, 28);
        leftEye.println(status);
        leftEye.display();
        
        drawNeutralEyes();
    }

    // ========================================================================
    // ANIMATIONS
    // ========================================================================

    void showStartupAnimation() {
        // Boot sequence
        showText("BOOT", 2);
        delay(500);
        
        showText("INIT", 2);
        delay(500);
        
        drawNeutralEyes();
        delay(300);
        
        blink();
        delay(BLINK_DURATION);
        
        drawHappyEyes();
        delay(1000);
        
        drawNeutralEyes();
    }

    void showLoadingAnimation() {
        for(int i = 0; i < 3; i++) {
            drawThinkingEyes();
            delay(300);
            drawNeutralEyes();
            delay(300);
        }
    }

    void showErrorAnimation() {
        for(int i = 0; i < 2; i++) {
            drawAngryEyes();
            delay(400);
            drawSadEyes();
            delay(400);
        }
        drawNeutralEyes();
    }

    // ========================================================================
    // UTILITY
    // ========================================================================

    bool isInitialized() { return displaysInitialized; }
    String getCurrentExpression() { return currentExpression; }
};

#endif // OLED_DISPLAY_H