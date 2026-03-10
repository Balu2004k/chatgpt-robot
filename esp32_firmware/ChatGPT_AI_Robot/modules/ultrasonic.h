/*
 * ULTRASONIC.H
 * HC-SR04 Ultrasonic Sensor Manager (3 sensors)
 * 
 * Manages three ultrasonic sensors for obstacle detection:
 * - Front-Right sensor
 * - Front-Left sensor  
 * - Back sensor
 * 
 * DETECTION ZONES:
 * - Critical: < 15cm - Emergency stop
 * - Close: < 30cm - Slow down
 * - Medium: < 50cm - Warning
 * - Far: < 100cm - Detection range
 * 
 * SAFETY FEATURES:
 * - Requires multiple consecutive readings for confirmation
 * - Timeout protection
 * - Invalid reading filtering
 */

#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <Arduino.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// SINGLE SENSOR CLASS
// ============================================================================

class UltrasonicSensor {
private:
    uint8_t trigPin;
    uint8_t echoPin;
    const char* sensorName;
    
    float currentDistance;
    float lastValidDistance;
    
    // Confidence filtering
    int consecutiveReadings;
    float lastReading;
    
public:
    UltrasonicSensor(uint8_t trig, uint8_t echo, const char* name) {
        trigPin = trig;
        echoPin = echo;
        sensorName = name;
        currentDistance = 999.0;
        lastValidDistance = 999.0;
        consecutiveReadings = 0;
        lastReading = 999.0;
    }

    void begin() {
        pinMode(trigPin, OUTPUT);
        pinMode(echoPin, INPUT);
        digitalWrite(trigPin, LOW);
        
        #if DEBUG_SENSORS
        Serial.print("[ULTRASONIC] ");
        Serial.print(sensorName);
        Serial.print(" initialized (Trig:");
        Serial.print(trigPin);
        Serial.print(" Echo:");
        Serial.print(echoPin);
        Serial.println(")");
        #endif
    }

    // Read distance in centimeters
    float readDistance() {
        // Send trigger pulse
        digitalWrite(trigPin, LOW);
        delayMicroseconds(2);
        digitalWrite(trigPin, HIGH);
        delayMicroseconds(ULTRASONIC_TRIGGER_US);
        digitalWrite(trigPin, LOW);
        
        // Measure echo pulse duration
        long duration = pulseIn(echoPin, HIGH, ULTRASONIC_TIMEOUT_US);
        
        // Calculate distance (speed of sound = 343 m/s = 0.0343 cm/µs)
        // Distance = (duration / 2) * 0.0343
        float distance = (duration / 2.0) * 0.0343;
        
        // Filter invalid readings
        if(duration == 0 || distance > OBSTACLE_DISTANCE_FAR || distance < 2.0) {
            distance = lastValidDistance; // Use last valid reading
        } else {
            lastValidDistance = distance;
        }
        
        // Confidence check - require consistent readings
        if(abs(distance - lastReading) < 5.0) {
            consecutiveReadings++;
        } else {
            consecutiveReadings = 1;
        }
        lastReading = distance;
        
        // Only update if confident
        if(consecutiveReadings >= SENSOR_CONFIDENCE_COUNT) {
            currentDistance = distance;
        }
        
        return currentDistance;
    }

    float getDistance() { return currentDistance; }
    const char* getName() { return sensorName; }
    
    bool isObstacleDetected(float threshold) {
        return currentDistance < threshold;
    }
};

// ============================================================================
// ULTRASONIC MANAGER CLASS (Manages all 3 sensors)
// ============================================================================

class UltrasonicManager {
private:
    UltrasonicSensor frontRight;
    UltrasonicSensor frontLeft;
    UltrasonicSensor back;
    
    bool obstacleAhead;
    bool obstacleBehind;
    bool criticalObstacle;
    
    unsigned long lastReadTime;

public:
    UltrasonicManager() :
        frontRight(ULTRA_FR_TRIG, ULTRA_FR_ECHO, "Front-Right"),
        frontLeft(ULTRA_FL_TRIG, ULTRA_FL_ECHO, "Front-Left"),
        back(ULTRA_BACK_TRIG, ULTRA_BACK_ECHO, "Back")
    {
        obstacleAhead = false;
        obstacleBehind = false;
        criticalObstacle = false;
        lastReadTime = 0;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin() {
        Serial.println("[ULTRASONIC] Initializing Front-Right...");
        frontRight.begin();
        Serial.println("[ULTRASONIC] Initializing Front-Left...");
        frontLeft.begin();
        Serial.println("[ULTRASONIC] Initializing Back...");
        back.begin();
        
        Serial.println("[ULTRASONIC] ✓ 3-sensor system pins configured");
        // We skip the initial updateAll() here to prevent boot hangs
        // First reading will happen in the main loop
    }

    // ========================================================================
    // SENSOR READING
    // ========================================================================

    void updateAll() {
        unsigned long currentTime = millis();
        
        // Rate limiting
        if(currentTime - lastReadTime < ULTRASONIC_SAMPLE_DELAY) {
            return;
        }
        lastReadTime = currentTime;
        
        // Read all sensors
        float distFR = frontRight.readDistance();
        float distFL = frontLeft.readDistance();
        float distBack = back.readDistance();
        
        #if DEBUG_SENSORS
        Serial.print("[ULTRASONIC] FR:");
        Serial.print(distFR, 1);
        Serial.print("cm  FL:");
        Serial.print(distFL, 1);
        Serial.print("cm  Back:");
        Serial.print(distBack, 1);
        Serial.println("cm");
        #endif
        
        // Determine obstacle status
        if(REQUIRE_BOTH_FRONT) {
            // Both front sensors must detect obstacle
            obstacleAhead = (distFR < OBSTACLE_DISTANCE_CLOSE) && 
                           (distFL < OBSTACLE_DISTANCE_CLOSE);
            
            criticalObstacle = (distFR < OBSTACLE_DISTANCE_CRITICAL) && 
                              (distFL < OBSTACLE_DISTANCE_CRITICAL);
        } else {
            // Any front sensor detection counts
            obstacleAhead = (distFR < OBSTACLE_DISTANCE_CLOSE) || 
                           (distFL < OBSTACLE_DISTANCE_CLOSE);
            
            criticalObstacle = (distFR < OBSTACLE_DISTANCE_CRITICAL) || 
                              (distFL < OBSTACLE_DISTANCE_CRITICAL);
        }
        
        obstacleBehind = (distBack < OBSTACLE_DISTANCE_CLOSE);
    }

    // ========================================================================
    // OBSTACLE DETECTION QUERIES
    // ========================================================================

    bool hasObstacleAhead() { return obstacleAhead; }
    bool hasObstacleBehind() { return obstacleBehind; }
    bool hasCriticalObstacle() { return criticalObstacle; }
    
    bool isClearAhead() { return !obstacleAhead; }
    bool isClearBehind() { return !obstacleBehind; }
    
    // Get minimum distance from front sensors
    float getMinFrontDistance() {
        return min(frontRight.getDistance(), frontLeft.getDistance());
    }
    
    // Get specific sensor distances
    float getFrontRightDistance() { return frontRight.getDistance(); }
    float getFrontLeftDistance() { return frontLeft.getDistance(); }
    float getBackDistance() { return back.getDistance(); }
    
    // Check if specific side is closer
    bool isLeftCloser() {
        return frontLeft.getDistance() < frontRight.getDistance();
    }
    
    bool isRightCloser() {
        return frontRight.getDistance() < frontLeft.getDistance();
    }

    // ========================================================================
    // NAVIGATION HELPERS
    // ========================================================================

    // Get recommended turn direction to avoid obstacle
    String getAvoidanceDirection() {
        if(!obstacleAhead) return "none";
        
        float distFR = frontRight.getDistance();
        float distFL = frontLeft.getDistance();
        
        if(distFL > distFR + 10) {
            return "left"; // More space on left
        } else if(distFR > distFL + 10) {
            return "right"; // More space on right
        } else {
            return "back"; // Both sides blocked, go backward
        }
    }

    // Check if path is safe for movement
    bool isSafeToMoveForward() {
        return !obstacleAhead && !criticalObstacle;
    }

    bool isSafeToMoveBackward() {
        return !obstacleBehind;
    }

    // Get distance category
    String getDistanceCategory(float distance) {
        if(distance < OBSTACLE_DISTANCE_CRITICAL) return "CRITICAL";
        if(distance < OBSTACLE_DISTANCE_CLOSE) return "CLOSE";
        if(distance < OBSTACLE_DISTANCE_MEDIUM) return "MEDIUM";
        if(distance < OBSTACLE_DISTANCE_FAR) return "FAR";
        return "CLEAR";
    }

    // ========================================================================
    // DIAGNOSTICS
    // ========================================================================

    void printStatus() {
        Serial.println("\n[ULTRASONIC] Sensor Status:");
        
        Serial.print("  Front-Right: ");
        Serial.print(frontRight.getDistance(), 1);
        Serial.print(" cm (");
        Serial.print(getDistanceCategory(frontRight.getDistance()));
        Serial.println(")");
        
        Serial.print("  Front-Left:  ");
        Serial.print(frontLeft.getDistance(), 1);
        Serial.print(" cm (");
        Serial.print(getDistanceCategory(frontLeft.getDistance()));
        Serial.println(")");
        
        Serial.print("  Back:        ");
        Serial.print(back.getDistance(), 1);
        Serial.print(" cm (");
        Serial.print(getDistanceCategory(back.getDistance()));
        Serial.println(")");
        
        Serial.print("\n  Obstacle Ahead: ");
        Serial.println(obstacleAhead ? "YES ⚠️" : "No");
        
        Serial.print("  Obstacle Behind: ");
        Serial.println(obstacleBehind ? "YES ⚠️" : "No");
        
        Serial.print("  Critical Obstacle: ");
        Serial.println(criticalObstacle ? "YES 🚨" : "No");
        
        if(obstacleAhead) {
            Serial.print("  Recommended Action: Turn ");
            Serial.println(getAvoidanceDirection());
        }
    }

    // Test all sensors
    void testSensors() {
        Serial.println("\n[ULTRASONIC] Testing sensors...");
        
        for(int i = 0; i < 10; i++) {
            updateAll();
            
            Serial.print("Test ");
            Serial.print(i + 1);
            Serial.print("/10: FR=");
            Serial.print(frontRight.getDistance(), 1);
            Serial.print(" FL=");
            Serial.print(frontLeft.getDistance(), 1);
            Serial.print(" Back=");
            Serial.println(back.getDistance(), 1);
            
            delay(200);
        }
        
        Serial.println("[ULTRASONIC] Test complete");
    }
};

#endif // ULTRASONIC_H