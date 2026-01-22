#pragma once

#include <cstdint>
#include <vector>
#include <string>

namespace sunone {

/**
 * @brief Represents a single detection from the AI model
 */
struct Detection {
    float x;          // Center X coordinate (normalized 0-1 or pixel)
    float y;          // Center Y coordinate (normalized 0-1 or pixel)
    float width;      // Bounding box width
    float height;     // Bounding box height
    int classId;      // Class ID from YOLO model
    float confidence; // Detection confidence score (0-1)

    // Convenience methods
    [[nodiscard]] float left() const noexcept { return x - width / 2.0f; }
    [[nodiscard]] float right() const noexcept { return x + width / 2.0f; }
    [[nodiscard]] float top() const noexcept { return y - height / 2.0f; }
    [[nodiscard]] float bottom() const noexcept { return y + height / 2.0f; }
    [[nodiscard]] float area() const noexcept { return width * height; }

    /**
     * @brief Calculate IoU (Intersection over Union) with another detection
     */
    [[nodiscard]] float iou(const Detection& other) const noexcept {
        float intersectLeft = std::max(left(), other.left());
        float intersectTop = std::max(top(), other.top());
        float intersectRight = std::min(right(), other.right());
        float intersectBottom = std::min(bottom(), other.bottom());

        float intersectWidth = std::max(0.0f, intersectRight - intersectLeft);
        float intersectHeight = std::max(0.0f, intersectBottom - intersectTop);
        float intersectArea = intersectWidth * intersectHeight;

        float unionArea = area() + other.area() - intersectArea;
        return (unionArea > 0.0f) ? (intersectArea / unionArea) : 0.0f;
    }
};

/**
 * @brief Configuration for AI inference
 */
struct InferenceConfig {
    std::string modelPath;           // Path to .onnx model file
    int inputWidth = 640;            // Model input width
    int inputHeight = 640;           // Model input height
    float confidenceThreshold = 0.5f;// Minimum confidence for detections
    float nmsThreshold = 0.45f;      // NMS IoU threshold
    bool useGPU = true;              // Use CUDA/DirectML if available
    int deviceId = 0;                // GPU device ID
};

/**
 * @brief Raw frame data from screen capture
 */
struct FrameData {
    std::vector<uint8_t> pixels;     // Raw pixel data (BGRA format)
    int width;                       // Frame width in pixels
    int height;                      // Frame height in pixels
    int channels = 4;                // Number of channels (BGRA = 4)
};

/**
 * @brief Target information for aiming
 */
struct Target {
    float screenX;     // Screen X coordinate (pixels)
    float screenY;     // Screen Y coordinate (pixels)
    float deltaX;      // Delta from crosshair X
    float deltaY;      // Delta from crosshair Y
    float distance;    // Distance from crosshair (pixels)
    int classId;       // Detection class ID
    float confidence;  // Detection confidence
    bool valid = false;// Whether target is valid
};

} // namespace sunone
