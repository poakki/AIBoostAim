#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace sunone {

/**
 * @brief Configuration for Roboflow/YOLO models
 */
struct ModelConfig {
    std::string modelPath;
    std::string labelsPath;
    std::vector<std::string> classNames;
    int inputWidth = 640;
    int inputHeight = 640;
    float confidenceThreshold = 0.5f;
    float nmsThreshold = 0.45f;
    int targetClassId = 0;  // Which class to aim at (e.g., "enemy" = 0)

    bool loadLabels(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return false;
        
        classNames.clear();
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty()) {
                classNames.push_back(line);
            }
        }
        return !classNames.empty();
    }

    bool loadFromRoboflow(const std::string& modelDir) {
        namespace fs = std::filesystem;
        
        // Look for .onnx file
        for (const auto& entry : fs::directory_iterator(modelDir)) {
            if (entry.path().extension() == ".onnx") {
                modelPath = entry.path().string();
                break;
            }
        }

        // Look for labels file (metadata.yaml, labels.txt, etc.)
        std::vector<std::string> labelFiles = {"labels.txt", "classes.txt", "coco.names"};
        for (const auto& labelFile : labelFiles) {
            std::string labelPath = modelDir + "/" + labelFile;
            if (fs::exists(labelPath)) {
                loadLabels(labelPath);
                break;
            }
        }

        return !modelPath.empty();
    }

    std::string getClassName(int classId) const {
        if (classId >= 0 && classId < static_cast<int>(classNames.size())) {
            return classNames[classId];
        }
        return "class_" + std::to_string(classId);
    }
};

/**
 * @brief Application settings
 */
struct AppSettings {
    // Aimbot settings
    bool enabled = false;
    bool autoFire = false;
    float aimSpeed = 1.0f;
    float smoothing = 0.3f;
    float fovRadius = 200.0f;  // Field of view radius in pixels
    int activationKey = VK_RBUTTON;  // Right mouse button

    // Visual settings
    bool showOverlay = true;
    bool showFPS = true;
    bool showDetections = true;
    bool showFOV = true;

    // Colors (RGBA)
    unsigned int colorEnemy = 0xFF00FFFF;      // Cyan
    unsigned int colorFOV = 0x8000FF00;        // Green semi-transparent
    unsigned int colorCrosshair = 0xFFFF00FF;  // Magenta
    unsigned int colorUI = 0xFF00D4FF;         // Neon blue
};

} // namespace sunone
