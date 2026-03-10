/*
 * TASK_MANAGER.H
 * Non-Blocking Task Scheduler for ESP32
 * 
 * This file implements a simple task scheduler that allows multiple
 * operations to run concurrently without using delay() which would
 * freeze the entire system.
 * 
 * HOW IT WORKS:
 * - Each task has an interval (how often it should run)
 * - Tasks check if enough time has passed since last execution
 * - Uses millis() for timing (non-blocking)
 * - Handles millis() overflow automatically
 * 
 * EXAMPLE TASKS:
 * - Check ultrasonic sensors every 100ms
 * - Update OLED display every 50ms
 * - Check WiFi connection every 10 seconds
 * - Monitor battery voltage every 30 seconds
 * - Blink eyes randomly every 3-7 seconds
 */

#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include <Arduino.h>
#include "../config/system_config.h"

// ============================================================================
// TASK STRUCTURE
// ============================================================================

// Individual task definition
struct Task {
    unsigned long interval;      // How often task should run (ms)
    unsigned long lastRun;       // Last execution time (ms)
    bool enabled;                // Is task active?
    const char* name;            // Task name for debugging
    
    // Constructor
    Task(const char* taskName = "Unnamed", unsigned long taskInterval = 1000) {
        name = taskName;
        interval = taskInterval;
        lastRun = 0;
        enabled = true;
    }
    
    // Check if task should run now
    bool shouldRun() {
        if(!enabled) return false;
        
        unsigned long currentTime = millis();
        
        // Handle millis() overflow (happens after ~49 days)
        if(currentTime < lastRun) {
            lastRun = currentTime;
        }
        
        if(currentTime - lastRun >= interval) {
            lastRun = currentTime;
            return true;
        }
        return false;
    }
    
    // Reset task timer
    void reset() {
        lastRun = millis();
    }
    
    // Enable/disable task
    void setEnabled(bool state) {
        enabled = state;
        if(state) {
            reset(); // Reset timer when re-enabling
        }
    }
    
    // Change task interval
    void setInterval(unsigned long newInterval) {
        interval = newInterval;
    }
    
    // Get time until next run
    unsigned long getTimeUntilNext() {
        unsigned long currentTime = millis();
        unsigned long elapsed = currentTime - lastRun;
        if(elapsed >= interval) {
            return 0;
        }
        return interval - elapsed;
    }
};

// ============================================================================
// TASK MANAGER CLASS
// ============================================================================

class TaskManager {
private:
    // Predefined tasks
    Task sensorTask;
    Task displayTask;
    Task wifiCheckTask;
    Task batteryCheckTask;
    Task heartbeatTask;
    Task blinkTask;
    Task stateUpdateTask;
    Task soundCheckTask;
    
    // Random blink timing
    unsigned long nextBlinkTime;
    
    // Performance monitoring
    unsigned long loopStartTime;
    unsigned long loopDuration;
    unsigned long maxLoopDuration;
    
public:
    // Constructor - initialize all tasks
    TaskManager() :
        sensorTask("Sensors", TASK_SENSOR_CHECK),
        displayTask("Display", TASK_DISPLAY_UPDATE),
        wifiCheckTask("WiFi", TASK_WIFI_CHECK),
        batteryCheckTask("Battery", TASK_BATTERY_CHECK),
        heartbeatTask("Heartbeat", TASK_HEARTBEAT),
        blinkTask("Blink", BLINK_INTERVAL_MIN),
        stateUpdateTask("StateUpdate", 100),
        soundCheckTask("Sound", 50)
    {
        nextBlinkTime = millis() + random(BLINK_INTERVAL_MIN, BLINK_INTERVAL_MAX);
        loopStartTime = 0;
        loopDuration = 0;
        maxLoopDuration = 0;
    }

    // ========================================================================
    // TASK EXECUTION CHECKS
    // ========================================================================

    // Check if sensor task should run
    bool shouldCheckSensors() {
        return sensorTask.shouldRun();
    }

    // Check if display should update
    bool shouldUpdateDisplay() {
        return displayTask.shouldRun();
    }

    // Check if WiFi should be checked
    bool shouldCheckWiFi() {
        return wifiCheckTask.shouldRun();
    }

    // Check if battery should be checked
    bool shouldCheckBattery() {
        return batteryCheckTask.shouldRun();
    }

    // Check if heartbeat should run
    bool shouldHeartbeat() {
        return heartbeatTask.shouldRun();
    }

    // Check if state machine should update
    bool shouldUpdateState() {
        return stateUpdateTask.shouldRun();
    }

    // Check if sound sensor should be read
    bool shouldCheckSound() {
        return soundCheckTask.shouldRun();
    }

    // Check if eyes should blink
    bool shouldBlink() {
        unsigned long currentTime = millis();
        if(currentTime >= nextBlinkTime) {
            // Schedule next blink randomly
            nextBlinkTime = currentTime + random(BLINK_INTERVAL_MIN, BLINK_INTERVAL_MAX);
            return true;
        }
        return false;
    }

    // ========================================================================
    // TASK CONTROL METHODS
    // ========================================================================

    // Enable/disable specific tasks
    void enableSensorTask(bool enable) { sensorTask.setEnabled(enable); }
    void enableDisplayTask(bool enable) { displayTask.setEnabled(enable); }
    void enableWiFiTask(bool enable) { wifiCheckTask.setEnabled(enable); }
    void enableBatteryTask(bool enable) { batteryCheckTask.setEnabled(enable); }
    void enableHeartbeatTask(bool enable) { heartbeatTask.setEnabled(enable); }
    void enableBlinkTask(bool enable) { blinkTask.setEnabled(enable); }
    void enableStateUpdateTask(bool enable) { stateUpdateTask.setEnabled(enable); }
    void enableSoundTask(bool enable) { soundCheckTask.setEnabled(enable); }

    // Change task intervals
    void setSensorInterval(unsigned long ms) { sensorTask.setInterval(ms); }
    void setDisplayInterval(unsigned long ms) { displayTask.setInterval(ms); }
    void setWiFiInterval(unsigned long ms) { wifiCheckTask.setInterval(ms); }
    void setBatteryInterval(unsigned long ms) { batteryCheckTask.setInterval(ms); }
    void setHeartbeatInterval(unsigned long ms) { heartbeatTask.setInterval(ms); }

    // Reset specific task timers
    void resetSensorTask() { sensorTask.reset(); }
    void resetDisplayTask() { displayTask.reset(); }
    void resetWiFiTask() { wifiCheckTask.reset(); }
    void resetBatteryTask() { batteryCheckTask.reset(); }

    // ========================================================================
    // PERFORMANCE MONITORING
    // ========================================================================

    // Call at start of main loop
    void beginLoop() {
        loopStartTime = micros();
    }

    // Call at end of main loop
    void endLoop() {
        loopDuration = micros() - loopStartTime;
        
        // Track maximum loop time
        if(loopDuration > maxLoopDuration) {
            maxLoopDuration = loopDuration;
        }
        
        #if MONITOR_LOOP_TIME
        // Warn if loop is taking too long (>100ms is concerning)
        if(loopDuration > 100000) { // 100ms in microseconds
            Serial.print("[PERF] Slow loop: ");
            Serial.print(loopDuration / 1000.0);
            Serial.println(" ms");
        }
        #endif
    }

    // Get last loop duration in milliseconds
    float getLastLoopTime() {
        return loopDuration / 1000.0;
    }

    // Get maximum loop duration
    float getMaxLoopTime() {
        return maxLoopDuration / 1000.0;
    }

    // Reset performance statistics
    void resetPerformanceStats() {
        maxLoopDuration = 0;
    }

    // ========================================================================
    // UTILITY METHODS
    // ========================================================================

    // Print task status (for debugging)
    void printTaskStatus() {
        Serial.println("\n[TASKS] Current Status:");
        Serial.println("┌────────────────┬──────────┬─────────┬──────────┐");
        Serial.println("│ Task Name      │ Interval │ Enabled │ Next Run │");
        Serial.println("├────────────────┼──────────┼─────────┼──────────┤");
        
        printTaskRow(sensorTask);
        printTaskRow(displayTask);
        printTaskRow(wifiCheckTask);
        printTaskRow(batteryCheckTask);
        printTaskRow(heartbeatTask);
        printTaskRow(blinkTask);
        printTaskRow(stateUpdateTask);
        printTaskRow(soundCheckTask);
        
        Serial.println("└────────────────┴──────────┴─────────┴──────────┘");
        
        #if MONITOR_LOOP_TIME
        Serial.print("Loop Performance: Last=");
        Serial.print(getLastLoopTime(), 2);
        Serial.print("ms, Max=");
        Serial.print(getMaxLoopTime(), 2);
        Serial.println("ms");
        #endif
    }

    // Helper to print individual task info
    void printTaskRow(Task& task) {
        char buffer[80];
        snprintf(buffer, sizeof(buffer), 
                 "│ %-14s │ %6lu ms│ %-7s │ %6lu ms│",
                 task.name,
                 task.interval,
                 task.enabled ? "Yes" : "No",
                 task.getTimeUntilNext());
        Serial.println(buffer);
    }

    // Delay without blocking (yields to system)
    static void nonBlockingDelay(unsigned long ms) {
        unsigned long start = millis();
        while(millis() - start < ms) {
            yield(); // Let ESP32 handle WiFi/system tasks
            delayMicroseconds(100); // Tiny delay to prevent tight loop
        }
    }

    // ========================================================================
    // ADVANCED SCHEDULING
    // ========================================================================

    // Run a function after a delay (non-blocking)
    // Returns true when the delay has elapsed
    static bool delayedAction(unsigned long& startTime, unsigned long delayMs) {
        if(startTime == 0) {
            startTime = millis();
            return false;
        }
        
        if(millis() - startTime >= delayMs) {
            startTime = 0; // Reset for next use
            return true;
        }
        
        return false;
    }

    // Execute action at specific interval
    // Usage: if(TaskManager::everyInterval(lastTime, 1000)) { /* runs every 1 sec */ }
    static bool everyInterval(unsigned long& lastTime, unsigned long interval) {
        unsigned long currentTime = millis();
        
        // Handle overflow
        if(currentTime < lastTime) {
            lastTime = currentTime;
        }
        
        if(currentTime - lastTime >= interval) {
            lastTime = currentTime;
            return true;
        }
        return false;
    }

    // Check if timeout has occurred
    static bool hasTimeout(unsigned long startTime, unsigned long timeout) {
        return (millis() - startTime) >= timeout;
    }

    // Get elapsed time since start
    static unsigned long getElapsed(unsigned long startTime) {
        return millis() - startTime;
    }

    // ========================================================================
    // MEMORY MONITORING (ESP32 specific)
    // ========================================================================

    #if MONITOR_MEMORY_USAGE
    void printMemoryUsage() {
        Serial.println("\n[MEMORY] Usage Statistics:");
        Serial.print("  Free Heap: ");
        Serial.print(ESP.getFreeHeap());
        Serial.println(" bytes");
        
        Serial.print("  Min Free Heap: ");
        Serial.print(ESP.getMinFreeHeap());
        Serial.println(" bytes");
        
        Serial.print("  Heap Size: ");
        Serial.print(ESP.getHeapSize());
        Serial.println(" bytes");
        
        Serial.print("  PSRAM Free: ");
        Serial.print(ESP.getFreePsram());
        Serial.println(" bytes");
        
        // Calculate percentage
        float heapUsage = 100.0 * (1.0 - (float)ESP.getFreeHeap() / ESP.getHeapSize());
        Serial.print("  Heap Usage: ");
        Serial.print(heapUsage, 1);
        Serial.println("%");
    }
    #endif
};

#endif // TASK_MANAGER_H