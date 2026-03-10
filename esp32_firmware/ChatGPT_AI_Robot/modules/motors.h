/*
 * MOTORS.H
 * L298N Motor Driver Control
 * 
 * Controls two DC motors for robot movement using L298N H-bridge driver.
 * 
 * MOTOR MOVEMENTS:
 * - Forward: Both motors rotate forward
 * - Backward: Both motors rotate backward
 * - Turn Left: Right motor forward, left motor backward (pivot turn)
 * - Turn Right: Left motor forward, right motor backward
 * - Curve Left: Right motor faster than left
 * - Curve Right: Left motor faster than right
 * - Stop: Both motors off
 * 
 * FEATURES:
 * - PWM speed control (0-255)
 * - Soft start/stop acceleration
 * - Motor calibration for straight movement
 * - Safety timeout to prevent overheating
 */

#ifndef MOTORS_H
#define MOTORS_H

#include <Arduino.h>
#include "../config/pin_config.h"
#include "../config/system_config.h"

// ============================================================================
// MOTOR CONTROLLER CLASS
// ============================================================================

class MotorController {
private:
    // Current motor speeds
    int leftSpeed;
    int rightSpeed;
    
    // Movement state
    bool isMoving;
    unsigned long moveStartTime;
    unsigned long moveDuration;
    
    // Soft start/stop
    int targetLeftSpeed;
    int targetRightSpeed;
    unsigned long lastAccelTime;

public:
    // Constructor
    MotorController() {
        leftSpeed = 0;
        rightSpeed = 0;
        isMoving = false;
        moveStartTime = 0;
        moveDuration = 0;
        targetLeftSpeed = 0;
        targetRightSpeed = 0;
        lastAccelTime = 0;
    }

    // ========================================================================
    // INITIALIZATION
    // ========================================================================

    void begin() {
        // Configure motor control pins as outputs
        pinMode(MOTOR_LEFT_IN1, OUTPUT);
        pinMode(MOTOR_LEFT_IN2, OUTPUT);
        pinMode(MOTOR_LEFT_ENA, OUTPUT);
        
        pinMode(MOTOR_RIGHT_IN3, OUTPUT);
        pinMode(MOTOR_RIGHT_IN4, OUTPUT);
        pinMode(MOTOR_RIGHT_ENB, OUTPUT);
        
        // Configure PWM
        // ESP32-S3 uses ledc for PWM (ESP32 Core 2.x compatible)
        ledcAttach(MOTOR_LEFT_ENA, 5000, 8);  // Pin, freq, resolution
        ledcAttach(MOTOR_RIGHT_ENB, 5000, 8); // Pin, freq, resolution
        
        // Start with motors stopped
        stop();
        
        Serial.println("[MOTORS] Motor controller initialized");
        
        #if DEBUG_MOTORS
        Serial.println("  Left Motor: IN1=" + String(MOTOR_LEFT_IN1) + 
                      " IN2=" + String(MOTOR_LEFT_IN2) + 
                      " ENA=" + String(MOTOR_LEFT_ENA));
        Serial.println("  Right Motor: IN3=" + String(MOTOR_RIGHT_IN3) + 
                      " IN4=" + String(MOTOR_RIGHT_IN4) + 
                      " ENB=" + String(MOTOR_RIGHT_ENB));
        #endif
    }

    // ========================================================================
    // LOW-LEVEL MOTOR CONTROL
    // ========================================================================

    // Set left motor direction and speed
    void setLeftMotor(int speed) {
        // Apply calibration
        speed = speed * MOTOR_LEFT_MULTIPLIER;
        speed = constrain(speed, -255, 255);
        
        if(speed > 0) {
            // Forward
            digitalWrite(MOTOR_LEFT_IN1, HIGH);
            digitalWrite(MOTOR_LEFT_IN2, LOW);
            ledcWrite(MOTOR_LEFT_ENA, speed);
        } else if(speed < 0) {
            // Backward
            digitalWrite(MOTOR_LEFT_IN1, LOW);
            digitalWrite(MOTOR_LEFT_IN2, HIGH);
            ledcWrite(MOTOR_LEFT_ENA, -speed);
        } else {
            // Stop
            digitalWrite(MOTOR_LEFT_IN1, LOW);
            digitalWrite(MOTOR_LEFT_IN2, LOW);
            ledcWrite(MOTOR_LEFT_ENA, 0);
        }
        
        leftSpeed = speed;
    }

    // Set right motor direction and speed
    void setRightMotor(int speed) {
        // Apply calibration
        speed = speed * MOTOR_RIGHT_MULTIPLIER;
        speed = constrain(speed, -255, 255);
        
        if(speed > 0) {
            // Forward
            digitalWrite(MOTOR_RIGHT_IN3, HIGH);
            digitalWrite(MOTOR_RIGHT_IN4, LOW);
            ledcWrite(MOTOR_RIGHT_ENB, speed);
        } else if(speed < 0) {
            // Backward
            digitalWrite(MOTOR_RIGHT_IN3, LOW);
            digitalWrite(MOTOR_RIGHT_IN4, HIGH);
            ledcWrite(MOTOR_RIGHT_ENB, -speed);
        } else {
            // Stop
            digitalWrite(MOTOR_RIGHT_IN3, LOW);
            digitalWrite(MOTOR_RIGHT_IN4, LOW);
            ledcWrite(MOTOR_RIGHT_ENB, 0);
        }
        
        rightSpeed = speed;
    }

    // Set both motors with soft start
    void setMotors(int left, int right) {
        if(MOTOR_SOFT_START && (leftSpeed == 0 || rightSpeed == 0)) {
            // Start soft acceleration
            targetLeftSpeed = left;
            targetRightSpeed = right;
            lastAccelTime = millis();
        } else {
            setLeftMotor(left);
            setRightMotor(right);
        }
    }

    // Update soft start/stop (call in main loop)
    void update() {
        // Handle soft start acceleration
        if(MOTOR_SOFT_START && (leftSpeed != targetLeftSpeed || rightSpeed != targetRightSpeed)) {
            unsigned long currentTime = millis();
            if(currentTime - lastAccelTime >= 20) { // Update every 20ms
                lastAccelTime = currentTime;
                
                // Gradually ramp to target speed
                if(leftSpeed < targetLeftSpeed) {
                    leftSpeed = min(leftSpeed + 10, targetLeftSpeed);
                } else if(leftSpeed > targetLeftSpeed) {
                    leftSpeed = max(leftSpeed - 10, targetLeftSpeed);
                }
                
                if(rightSpeed < targetRightSpeed) {
                    rightSpeed = min(rightSpeed + 10, targetRightSpeed);
                } else if(rightSpeed > targetRightSpeed) {
                    rightSpeed = max(rightSpeed - 10, targetRightSpeed);
                }
                
                setLeftMotor(leftSpeed);
                setRightMotor(rightSpeed);
            }
        }
        
        // Check movement timeout
        if(isMoving && moveDuration > 0) {
            if(millis() - moveStartTime >= moveDuration) {
                stop();
                isMoving = false;
            }
        }
    }

    // ========================================================================
    // HIGH-LEVEL MOVEMENT COMMANDS
    // ========================================================================

    // Move forward at specified speed
    void forward(int speed = MOTOR_DEFAULT_SPEED, unsigned long duration = 0) {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Forward at speed " + String(speed));
        #endif
        
        setMotors(speed, speed);
        startMovement(duration);
    }

    // Move backward at specified speed
    void backward(int speed = MOTOR_REVERSE_SPEED, unsigned long duration = 0) {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Backward at speed " + String(speed));
        #endif
        
        setMotors(-speed, -speed);
        startMovement(duration);
    }

    // Turn left (pivot turn - right motor forward, left motor backward)
    void turnLeft(int speed = MOTOR_TURN_SPEED, unsigned long duration = 0) {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Turn Left");
        #endif
        
        setMotors(-speed, speed);
        startMovement(duration);
    }

    // Turn right (pivot turn - left motor forward, right motor backward)
    void turnRight(int speed = MOTOR_TURN_SPEED, unsigned long duration = 0) {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Turn Right");
        #endif
        
        setMotors(speed, -speed);
        startMovement(duration);
    }

    // Curve left (slow left motor, full speed right motor)
    void curveLeft(int baseSpeed = MOTOR_DEFAULT_SPEED) {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Curve Left");
        #endif
        
        setMotors(baseSpeed / 2, baseSpeed);
        startMovement(0);
    }

    // Curve right (full speed left motor, slow right motor)
    void curveRight(int baseSpeed = MOTOR_DEFAULT_SPEED) {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Curve Right");
        #endif
        
        setMotors(baseSpeed, baseSpeed / 2);
        startMovement(0);
    }

    // Stop motors
    void stop() {
        #if DEBUG_MOTORS
        Serial.println("[MOTORS] Stop");
        #endif
        
        if(MOTOR_BRAKE_ON_STOP) {
            // Active braking - short both motor terminals
            digitalWrite(MOTOR_LEFT_IN1, HIGH);
            digitalWrite(MOTOR_LEFT_IN2, HIGH);
            digitalWrite(MOTOR_RIGHT_IN3, HIGH);
            digitalWrite(MOTOR_RIGHT_IN4, HIGH);
            delay(50); // Brief brake pulse
        }
        
        setLeftMotor(0);
        setRightMotor(0);
        isMoving = false;
        moveDuration = 0;
    }

    // Emergency stop (immediate halt)
    void emergencyStop() {
        Serial.println("[MOTORS] 🚨 EMERGENCY STOP");
        
        // Disable PWM immediately
        ledcWrite(MOTOR_LEFT_ENA, 0);
        ledcWrite(MOTOR_RIGHT_ENB, 0);
        
        // Set all pins low
        digitalWrite(MOTOR_LEFT_IN1, LOW);
        digitalWrite(MOTOR_LEFT_IN2, LOW);
        digitalWrite(MOTOR_RIGHT_IN3, LOW);
        digitalWrite(MOTOR_RIGHT_IN4, LOW);
        
        leftSpeed = 0;
        rightSpeed = 0;
        isMoving = false;
    }

    // ========================================================================
    // PRESET MOVEMENTS (for AI commands)
    // ========================================================================

    void moveForwardCommand() {
        forward(MOTOR_DEFAULT_SPEED, MOVE_FORWARD_TIME);
    }

    void moveBackwardCommand() {
        backward(MOTOR_REVERSE_SPEED, MOVE_BACKWARD_TIME);
    }

    void turnLeftCommand() {
        turnLeft(MOTOR_TURN_SPEED, TURN_LEFT_TIME);
    }

    void turnRightCommand() {
        turnRight(MOTOR_TURN_SPEED, TURN_RIGHT_TIME);
    }

    void turnAroundCommand() {
        turnRight(MOTOR_TURN_SPEED, TURN_AROUND_TIME);
    }

    // ========================================================================
    // STATUS GETTERS
    // ========================================================================

    bool getIsMoving() { return isMoving; }
    int getLeftSpeed() { return leftSpeed; }
    int getRightSpeed() { return rightSpeed; }
    
    String getMovementStatus() {
        if(!isMoving) return "Stopped";
        if(leftSpeed > 0 && rightSpeed > 0) return "Forward";
        if(leftSpeed < 0 && rightSpeed < 0) return "Backward";
        if(leftSpeed < 0 && rightSpeed > 0) return "Turning Left";
        if(leftSpeed > 0 && rightSpeed < 0) return "Turning Right";
        if(leftSpeed != rightSpeed) return "Curving";
        return "Moving";
    }

    // ========================================================================
    // UTILITY METHODS
    // ========================================================================

private:
    void startMovement(unsigned long duration) {
        isMoving = true;
        moveStartTime = millis();
        moveDuration = duration;
    }

public:
    void printStatus() {
        Serial.println("\n[MOTORS] Status:");
        Serial.print("  Left Speed: ");
        Serial.println(leftSpeed);
        Serial.print("  Right Speed: ");
        Serial.println(rightSpeed);
        Serial.print("  Status: ");
        Serial.println(getMovementStatus());
        Serial.print("  Is Moving: ");
        Serial.println(isMoving ? "Yes" : "No");
    }
};

#endif // MOTORS_H