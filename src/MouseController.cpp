#include "MouseController.h"

#include <algorithm>
#include <cmath>

namespace sunone {

MouseController::MouseController(const MouseConfig& config)
    : m_config(config)
    , m_lastMoveTime(std::chrono::steady_clock::now())
{
    // Initialize PID controllers with config values
    m_pidX.kP = m_config.pidP;
    m_pidX.kI = m_config.pidI;
    m_pidX.kD = m_config.pidD;
    
    m_pidY.kP = m_config.pidP;
    m_pidY.kI = m_config.pidI;
    m_pidY.kD = m_config.pidD;
}

void MouseController::move(float deltaX, float deltaY) {
    // Apply sensitivity
    deltaX *= m_config.sensitivity;
    deltaY *= m_config.sensitivity;
    
    // Apply smoothing (exponential moving average)
    m_smoothedDeltaX = m_smoothedDeltaX * m_config.smoothing + deltaX * (1.0f - m_config.smoothing);
    m_smoothedDeltaY = m_smoothedDeltaY * m_config.smoothing + deltaY * (1.0f - m_config.smoothing);
    
    // Clamp to max speed
    float magnitude = std::sqrt(m_smoothedDeltaX * m_smoothedDeltaX + m_smoothedDeltaY * m_smoothedDeltaY);
    if (magnitude > m_config.maxSpeed) {
        float scale = m_config.maxSpeed / magnitude;
        m_smoothedDeltaX *= scale;
        m_smoothedDeltaY *= scale;
    }
    
    // Apply deadzone
    if (magnitude < m_config.deadzone) {
        return;
    }
    
    // Convert to integer and send
    int moveX = static_cast<int>(std::round(m_smoothedDeltaX));
    int moveY = static_cast<int>(std::round(m_smoothedDeltaY));
    
    if (moveX != 0 || moveY != 0) {
        moveRaw(moveX, moveY);
    }
}

void MouseController::moveRaw(int deltaX, int deltaY) {
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    input.mi.dx = deltaX;
    input.mi.dy = deltaY;
    
    SendInput(1, &input, sizeof(INPUT));
}

bool MouseController::moveTowards(float targetDeltaX, float targetDeltaY) {
    // Check if already at target
    float distance = std::sqrt(targetDeltaX * targetDeltaX + targetDeltaY * targetDeltaY);
    if (distance < m_config.deadzone) {
        m_pidX.reset();
        m_pidY.reset();
        return true;
    }
    
    // Calculate delta time
    auto now = std::chrono::steady_clock::now();
    float deltaTime = std::chrono::duration<float>(now - m_lastMoveTime).count();
    m_lastMoveTime = now;
    
    // Clamp delta time to prevent large jumps
    deltaTime = std::clamp(deltaTime, 0.001f, 0.1f);
    
    float moveX, moveY;
    
    if (m_config.usePID) {
        // Use PID controller for smooth approach
        moveX = m_pidX.calculate(targetDeltaX, deltaTime);
        moveY = m_pidY.calculate(targetDeltaY, deltaTime);
    } else {
        // Simple proportional movement
        moveX = targetDeltaX * m_config.sensitivity;
        moveY = targetDeltaY * m_config.sensitivity;
    }
    
    // Clamp to max speed
    float moveMagnitude = std::sqrt(moveX * moveX + moveY * moveY);
    if (moveMagnitude > m_config.maxSpeed) {
        float scale = m_config.maxSpeed / moveMagnitude;
        moveX *= scale;
        moveY *= scale;
    }
    
    // Send movement
    int intMoveX = static_cast<int>(std::round(moveX));
    int intMoveY = static_cast<int>(std::round(moveY));
    
    if (intMoveX != 0 || intMoveY != 0) {
        moveRaw(intMoveX, intMoveY);
    }
    
    return false;
}

void MouseController::click() {
    INPUT inputs[2] = {};
    
    // Mouse down
    inputs[0].type = INPUT_MOUSE;
    inputs[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    
    // Mouse up
    inputs[1].type = INPUT_MOUSE;
    inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    
    SendInput(2, inputs, sizeof(INPUT));
}

void MouseController::mouseDown() {
    if (m_isMouseDown) return;
    
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    
    SendInput(1, &input, sizeof(INPUT));
    m_isMouseDown = true;
}

void MouseController::mouseUp() {
    if (!m_isMouseDown) return;
    
    INPUT input = {};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
    
    SendInput(1, &input, sizeof(INPUT));
    m_isMouseDown = false;
}

void MouseController::reset() {
    m_pidX.reset();
    m_pidY.reset();
    m_smoothedDeltaX = 0.0f;
    m_smoothedDeltaY = 0.0f;
    m_lastMoveTime = std::chrono::steady_clock::now();
    
    if (m_isMouseDown) {
        mouseUp();
    }
}

void MouseController::setConfig(const MouseConfig& config) {
    m_config = config;
    
    m_pidX.kP = m_config.pidP;
    m_pidX.kI = m_config.pidI;
    m_pidX.kD = m_config.pidD;
    
    m_pidY.kP = m_config.pidP;
    m_pidY.kI = m_config.pidI;
    m_pidY.kD = m_config.pidD;
}

} // namespace sunone
