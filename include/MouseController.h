#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <cmath>
#include <chrono>
#include <algorithm>

namespace sunone {

/**
 * @brief PID Controller for smooth mouse movement
 */
struct PIDController {
    float kP = 0.5f;      // Proportional gain
    float kI = 0.0f;      // Integral gain
    float kD = 0.1f;      // Derivative gain
    
    float integral = 0.0f;
    float lastError = 0.0f;
    
    void reset() {
        integral = 0.0f;
        lastError = 0.0f;
    }
    
    float calculate(float error, float deltaTime) {
        integral += error * deltaTime;
        
        // Anti-windup: limit integral
        integral = std::clamp(integral, -100.0f, 100.0f);
        
        float derivative = (deltaTime > 0.0f) ? (error - lastError) / deltaTime : 0.0f;
        lastError = error;
        
        return kP * error + kI * integral + kD * derivative;
    }
};

/**
 * @brief Mouse controller configuration
 */
struct MouseConfig {
    float sensitivity = 1.0f;      // Mouse movement multiplier
    float smoothing = 0.5f;        // Smoothing factor (0-1, higher = smoother)
    float maxSpeed = 50.0f;        // Max pixels per move
    float deadzone = 2.0f;         // Ignore movements smaller than this
    bool usePID = true;            // Enable PID smoothing
    
    // PID gains
    float pidP = 0.6f;
    float pidI = 0.0f;
    float pidD = 0.15f;
};

/**
 * @brief Software-based mouse controller using Windows SendInput API
 * 
 * Note: SendInput may be detected by some anti-cheats. For educational
 * purposes only. Consider using Interception driver for lower-level access.
 */
class MouseController {
public:
    explicit MouseController(const MouseConfig& config = {});
    ~MouseController() = default;
    
    /**
     * @brief Move mouse by relative amount (with smoothing)
     * @param deltaX Horizontal movement
     * @param deltaY Vertical movement
     */
    void move(float deltaX, float deltaY);
    
    /**
     * @brief Move mouse directly without smoothing
     */
    void moveRaw(int deltaX, int deltaY);
    
    /**
     * @brief Move towards target with PID smoothing
     * @param targetDeltaX Target X offset from current position
     * @param targetDeltaY Target Y offset from current position
     * @return true if reached target (within deadzone)
     */
    bool moveTowards(float targetDeltaX, float targetDeltaY);
    
    /**
     * @brief Simulate left mouse button click
     */
    void click();
    
    /**
     * @brief Hold left mouse button down
     */
    void mouseDown();
    
    /**
     * @brief Release left mouse button
     */
    void mouseUp();
    
    /**
     * @brief Reset PID controller state
     */
    void reset();
    
    /**
     * @brief Update configuration
     */
    void setConfig(const MouseConfig& config);
    
    /**
     * @brief Get current configuration
     */
    [[nodiscard]] const MouseConfig& getConfig() const noexcept { return m_config; }
    
    /**
     * @brief Check if left mouse button is currently held
     */
    [[nodiscard]] bool isMouseDown() const noexcept { return m_isMouseDown; }

private:
    MouseConfig m_config;
    PIDController m_pidX;
    PIDController m_pidY;
    
    std::chrono::steady_clock::time_point m_lastMoveTime;
    bool m_isMouseDown = false;
    
    // Smoothing state
    float m_smoothedDeltaX = 0.0f;
    float m_smoothedDeltaY = 0.0f;
};

} // namespace sunone
