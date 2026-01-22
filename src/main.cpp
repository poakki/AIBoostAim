/**
 * SunoneCloneCPP - AI-Powered Aimbot
 * 
 * Main entry point demonstrating the AI inference pipeline.
 * 
 * Build Instructions:
 * 1. Install ONNX Runtime from https://github.com/microsoft/onnxruntime/releases
 * 2. Configure CMake with ONNXRUNTIME_ROOT pointing to your installation
 * 3. Build with Visual Studio 2022 or CMake
 * 
 * Usage:
 *   SunoneCloneCPP.exe <model.onnx>
 */

#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <cmath>

#include "Types.h"
#include "AIInference.h"
#include "MouseController.h"

// Placeholder for screen capture (DXGI) - to be implemented
namespace sunone {

/**
 * @brief Find the target closest to screen center (crosshair)
 */
Target findPriorityTarget(
    const std::vector<Detection>& detections,
    int screenWidth,
    int screenHeight,
    int targetClassId = -1)  // -1 = any class
{
    Target bestTarget;
    float crosshairX = screenWidth / 2.0f;
    float crosshairY = screenHeight / 2.0f;
    float minDistance = std::numeric_limits<float>::max();

    for (const auto& det : detections) {
        // Filter by class if specified
        if (targetClassId >= 0 && det.classId != targetClassId) {
            continue;
        }

        // Calculate distance from crosshair to detection center
        float deltaX = det.x - crosshairX;
        float deltaY = det.y - crosshairY;
        float distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);

        if (distance < minDistance) {
            minDistance = distance;
            bestTarget.screenX = det.x;
            bestTarget.screenY = det.y;
            bestTarget.deltaX = deltaX;
            bestTarget.deltaY = deltaY;
            bestTarget.distance = distance;
            bestTarget.classId = det.classId;
            bestTarget.confidence = det.confidence;
            bestTarget.valid = true;
        }
    }

    return bestTarget;
}

} // namespace sunone

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " <model.onnx>\n"
              << "\n"
              << "Options:\n"
              << "  model.onnx    Path to YOLO ONNX model file\n"
              << "\n"
              << "Example:\n"
              << "  " << programName << " models/yolov8n.onnx\n";
}

int main(int argc, char* argv[]) {
    std::cout << "===========================================\n"
              << "   SunoneCloneCPP - AI Aimbot Framework    \n"
              << "===========================================\n\n";

    // Parse command line arguments
    std::string modelPath;
    if (argc >= 2) {
        modelPath = argv[1];
    } else {
        // Default model path for testing
        modelPath = "models/yolov8n.onnx";
        std::cout << "[INFO] No model path provided, using default: " << modelPath << "\n\n";
    }

    // Configure inference
    sunone::InferenceConfig config;
    config.modelPath = modelPath;
    config.inputWidth = 640;
    config.inputHeight = 640;
    config.confidenceThreshold = 0.5f;
    config.nmsThreshold = 0.45f;
    config.useGPU = true;
    config.deviceId = 0;

    std::cout << "[CONFIG] Model: " << config.modelPath << "\n"
              << "[CONFIG] Input size: " << config.inputWidth << "x" << config.inputHeight << "\n"
              << "[CONFIG] Confidence threshold: " << config.confidenceThreshold << "\n"
              << "[CONFIG] NMS threshold: " << config.nmsThreshold << "\n"
              << "[CONFIG] GPU enabled: " << (config.useGPU ? "yes" : "no") << "\n\n";

    // Initialize AI inference
    sunone::AIInference ai(config);

    std::cout << "[INIT] Loading model...\n";
    if (!ai.loadModel()) {
        std::cerr << "[ERROR] Failed to load model. Please check the path and try again.\n";
        std::cerr << "[HINT] Download a YOLO model from Ultralytics and export to ONNX format.\n";
        return 1;
    }

    std::cout << "[INIT] Model loaded successfully!\n\n";

    // Demo: Create a fake frame for testing (normally this comes from DXGI capture)
    const int testWidth = 1920;
    const int testHeight = 1080;
    
    sunone::FrameData testFrame;
    testFrame.width = testWidth;
    testFrame.height = testHeight;
    testFrame.channels = 4;
    testFrame.pixels.resize(testWidth * testHeight * 4, 128); // Gray image

    std::cout << "[TEST] Running inference on test frame (" 
              << testWidth << "x" << testHeight << ")...\n";

    // Run inference
    auto detections = ai.detect(testFrame);

    std::cout << "[RESULT] Inference time: " << ai.getLastInferenceTimeMs() << " ms\n"
              << "[RESULT] Detections found: " << detections.size() << "\n\n";

    // Print detections
    for (size_t i = 0; i < detections.size(); ++i) {
        const auto& det = detections[i];
        std::cout << "  Detection " << (i + 1) << ":\n"
                  << "    Position: (" << det.x << ", " << det.y << ")\n"
                  << "    Size: " << det.width << " x " << det.height << "\n"
                  << "    Class: " << det.classId << "\n"
                  << "    Confidence: " << (det.confidence * 100.0f) << "%\n";
    }

    // Find priority target
    if (!detections.empty()) {
        auto target = sunone::findPriorityTarget(detections, testWidth, testHeight);
        if (target.valid) {
            std::cout << "\n[TARGET] Priority target found:\n"
                      << "    Screen position: (" << target.screenX << ", " << target.screenY << ")\n"
                      << "    Delta from crosshair: (" << target.deltaX << ", " << target.deltaY << ")\n"
                      << "    Distance: " << target.distance << " px\n";
        }
    }

    // Demo: MouseController with PID
    std::cout << "\n[MOUSE] Initializing MouseController...\n";
    sunone::MouseConfig mouseConfig;
    mouseConfig.sensitivity = 1.0f;
    mouseConfig.smoothing = 0.3f;
    mouseConfig.maxSpeed = 40.0f;
    mouseConfig.deadzone = 2.0f;
    mouseConfig.usePID = true;
    mouseConfig.pidP = 0.6f;
    mouseConfig.pidD = 0.15f;
    
    sunone::MouseController mouse(mouseConfig);
    std::cout << "[MOUSE] MouseController ready (SendInput + PID)\n";

    std::cout << "\n[INFO] Framework test complete.\n"
              << "[INFO] Next steps:\n"
              << "    1. Integrate DXGI screen capture (ScreenCapture class)\n"
              << "    2. Build the main loop with proper timing\n"
              << "    3. Add hotkey support (activation key)\n";

    return 0;
}
