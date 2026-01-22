/**
 * SunoneCloneCPP - AI-Powered Aimbot
 * Professional GUI Edition
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <atomic>
#include <cmath>
#include <filesystem>

#include "Types.h"
#include "Config.h"
#include "AIInference.h"
#include "MouseController.h"
#include "Overlay.h"
#include "GUI.h"

#pragma comment(linker, "/SUBSYSTEM:WINDOWS")

namespace sunone {

class Application {
public:
    bool initialize() {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

        // Get screen dimensions
        m_screenWidth = GetSystemMetrics(SM_CXSCREEN);
        m_screenHeight = GetSystemMetrics(SM_CYSCREEN);
        m_centerX = m_screenWidth / 2.0f;
        m_centerY = m_screenHeight / 2.0f;

        // Create GUI
        if (!m_gui.create()) {
            MessageBoxW(nullptr, L"Failed to create GUI", L"Error", MB_ICONERROR);
            return false;
        }

        // Set callbacks
        m_gui.setOnStart([this](const std::string& path) { onStart(path); });
        m_gui.setOnStop([this]() { onStop(); });
        m_gui.setOnSettingsChanged([this](const AppSettings& s) { onSettingsChanged(s); });

        // Create overlay
        m_overlay.initialize(m_screenWidth, m_screenHeight);
        m_overlay.setVisible(false);

        // Initialize mouse controller
        MouseConfig mouseConfig;
        mouseConfig.sensitivity = 1.0f;
        mouseConfig.smoothing = 0.3f;
        mouseConfig.maxSpeed = 50.0f;
        mouseConfig.usePID = true;
        m_mouse = std::make_unique<MouseController>(mouseConfig);

        return true;
    }

    void run() {
        m_running = true;
        auto lastTime = std::chrono::high_resolution_clock::now();
        int frameCount = 0;
        float fps = 0.0f;

        while (m_running) {
            auto frameStart = std::chrono::high_resolution_clock::now();

            // Process messages
            if (!m_gui.processMessages()) {
                m_running = false;
                break;
            }
            m_overlay.processMessages();

            // Handle global hotkeys
            handleHotkeys();

            // Run aimbot if active
            if (m_aimActive && m_ai && m_ai->isReady()) {
                runAimbot();
            }

            // Render overlay
            if (m_settings.showOverlay) {
                renderOverlay(fps);
            }

            // Update GUI status
            bool aiming = m_aimActive && isAimKeyPressed() && !m_lastDetections.empty();
            m_gui.update(fps, static_cast<int>(m_lastDetections.size()), aiming);

            // Calculate FPS
            frameCount++;
            auto now = std::chrono::high_resolution_clock::now();
            float elapsed = std::chrono::duration<float>(now - lastTime).count();
            if (elapsed >= 1.0f) {
                fps = frameCount / elapsed;
                frameCount = 0;
                lastTime = now;
            }

            // Frame timing
            auto frameEnd = std::chrono::high_resolution_clock::now();
            auto frameDuration = std::chrono::duration<float, std::milli>(frameEnd - frameStart).count();
            if (frameDuration < 8.0f) {
                std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(8.0f - frameDuration)));
            }
        }
    }

    void shutdown() {
        m_aimActive = false;
        m_overlay.shutdown();
        m_gui.destroy();
        CoUninitialize();
    }

private:
    void onStart(const std::string& modelPath) {
        namespace fs = std::filesystem;

        // Load model
        ModelConfig modelConfig;
        if (fs::is_directory(modelPath)) {
            if (!modelConfig.loadFromRoboflow(modelPath)) {
                MessageBoxW(m_gui.getHandle(), L"No ONNX model found in folder", L"Error", MB_ICONERROR);
                return;
            }
        } else {
            modelConfig.modelPath = modelPath;
            fs::path dir = fs::path(modelPath).parent_path();
            for (const auto& f : {"labels.txt", "classes.txt"}) {
                if (fs::exists(dir / f)) {
                    modelConfig.loadLabels((dir / f).string());
                    break;
                }
            }
        }

        // Initialize AI
        InferenceConfig config;
        config.modelPath = modelConfig.modelPath;
        config.inputWidth = modelConfig.inputWidth;
        config.inputHeight = modelConfig.inputHeight;
        config.confidenceThreshold = modelConfig.confidenceThreshold;
        config.nmsThreshold = modelConfig.nmsThreshold;
        config.useGPU = true;

        m_ai = std::make_unique<AIInference>(config);
        
        if (!m_ai->loadModel()) {
            MessageBoxW(m_gui.getHandle(), L"Failed to load model", L"Error", MB_ICONERROR);
            m_ai.reset();
            return;
        }

        m_modelConfig = modelConfig;
        m_aimActive = true;
        m_overlay.setVisible(m_settings.showOverlay);
    }

    void onStop() {
        m_aimActive = false;
        m_overlay.setVisible(false);
        m_ai.reset();
        m_lastDetections.clear();
    }

    void onSettingsChanged(const AppSettings& settings) {
        m_settings = settings;
        
        if (m_mouse) {
            MouseConfig mc;
            mc.sensitivity = settings.aimSpeed;
            mc.smoothing = settings.smoothing;
            mc.maxSpeed = 50.0f;
            mc.usePID = true;
            m_mouse->setConfig(mc);
        }

        m_overlay.setVisible(m_aimActive && settings.showOverlay);
    }

    void handleHotkeys() {
        // F1 - Toggle aimbot enable
        if (GetAsyncKeyState(VK_F1) & 1) {
            m_settings.enabled = !m_settings.enabled;
        }

        // F2 - Toggle overlay
        if (GetAsyncKeyState(VK_F2) & 1) {
            m_settings.showOverlay = !m_settings.showOverlay;
            m_overlay.setVisible(m_aimActive && m_settings.showOverlay);
        }
    }

    bool isAimKeyPressed() {
        return (GetAsyncKeyState(m_settings.activationKey) & 0x8000) != 0;
    }

    void runAimbot() {
        // Create frame (replace with actual screen capture)
        FrameData frame;
        frame.width = m_screenWidth;
        frame.height = m_screenHeight;
        frame.pixels.resize(frame.width * frame.height * 4, 128);

        // Detect
        m_lastDetections = m_ai->detect(frame);

        // Find target
        Target target = findBestTarget();

        // Aim
        if (m_settings.enabled && target.valid && isAimKeyPressed()) {
            m_mouse->moveTowards(target.deltaX * m_settings.aimSpeed,
                                 target.deltaY * m_settings.aimSpeed);
        }

        m_lastTarget = target;
    }

    Target findBestTarget() {
        Target best;
        float minDist = m_settings.fovRadius;

        for (const auto& det : m_lastDetections) {
            if (m_modelConfig.targetClassId >= 0 && det.classId != m_modelConfig.targetClassId) {
                continue;
            }

            float dx = det.x - m_centerX;
            float dy = det.y - m_centerY;
            float dist = std::sqrt(dx * dx + dy * dy);

            if (dist < minDist) {
                minDist = dist;
                best.screenX = det.x;
                best.screenY = det.y;
                best.deltaX = dx;
                best.deltaY = dy;
                best.distance = dist;
                best.classId = det.classId;
                best.confidence = det.confidence;
                best.valid = true;
            }
        }

        return best;
    }

    void renderOverlay(float fps) {
        m_overlay.beginFrame();

        // Crosshair
        m_overlay.drawCrosshair(m_centerX, m_centerY, 20.0f, m_settings.colorCrosshair);

        // FOV
        if (m_settings.showFOV) {
            m_overlay.drawFOVCircle(m_centerX, m_centerY, m_settings.fovRadius, m_settings.colorFOV);
        }

        // Detections
        if (m_settings.showDetections) {
            for (const auto& det : m_lastDetections) {
                std::wstring label = std::to_wstring(static_cast<int>(det.confidence * 100)) + L"%";
                if (det.classId < static_cast<int>(m_modelConfig.classNames.size())) {
                    std::string cn = m_modelConfig.classNames[det.classId];
                    label = std::wstring(cn.begin(), cn.end()) + L" " + label;
                }
                m_overlay.drawDetectionBox(det, m_settings.colorEnemy, label);
            }
        }

        // Target indicator
        if (m_lastTarget.valid) {
            m_overlay.drawTargetIndicator(m_lastTarget.screenX, m_lastTarget.screenY, 0xFFFF0000);
        }

        // Status panel
        m_overlay.drawStatusPanel(10.0f, 10.0f, m_settings, fps, static_cast<int>(m_lastDetections.size()));

        m_overlay.endFrame();
    }

private:
    // GUI and Overlay
    GUI m_gui;
    Overlay m_overlay;

    // Core components
    std::unique_ptr<AIInference> m_ai;
    std::unique_ptr<MouseController> m_mouse;

    // Configuration
    ModelConfig m_modelConfig;
    AppSettings m_settings;

    // State
    bool m_running = false;
    bool m_aimActive = false;
    int m_screenWidth = 1920;
    int m_screenHeight = 1080;
    float m_centerX = 960.0f;
    float m_centerY = 540.0f;

    std::vector<Detection> m_lastDetections;
    Target m_lastTarget;
};

} // namespace sunone

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    sunone::Application app;

    if (!app.initialize()) {
        return 1;
    }

    app.run();
    app.shutdown();

    return 0;
}
