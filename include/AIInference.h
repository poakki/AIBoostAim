#pragma once

#include <memory>
#include <vector>
#include <string>
#include <cstdint>
#include <algorithm>

#include "Types.h"
#include <onnxruntime_cxx_api.h>

namespace sunone {

/**
 * @brief AI Inference engine using ONNX Runtime for YOLO object detection
 * 
 * This class handles:
 * - Loading ONNX models (YOLOv5/v8 format)
 * - Image preprocessing (resize, normalize, BGRA->RGB)
 * - Running inference on GPU (CUDA/DirectML) or CPU
 * - Post-processing with Non-Maximum Suppression (NMS)
 */
class AIInference {
public:
    /**
     * @brief Construct AIInference with configuration
     * @param config Inference configuration
     */
    explicit AIInference(const InferenceConfig& config);

    /**
     * @brief Destructor
     */
    ~AIInference();

    // Non-copyable, movable
    AIInference(const AIInference&) = delete;
    AIInference& operator=(const AIInference&) = delete;
    AIInference(AIInference&&) noexcept;
    AIInference& operator=(AIInference&&) noexcept;

    /**
     * @brief Load the ONNX model from file
     * @return true if model loaded successfully
     */
    [[nodiscard]] bool loadModel();

    /**
     * @brief Check if model is loaded and ready
     */
    [[nodiscard]] bool isReady() const noexcept;

    /**
     * @brief Run inference on a frame
     * @param frame Raw frame data from screen capture (BGRA format)
     * @return Vector of detections, empty if no detections or error
     */
    [[nodiscard]] std::vector<Detection> detect(const FrameData& frame);

    /**
     * @brief Run inference on raw pixel data
     * @param pixels Raw pixel data (BGRA format)
     * @param pixelCount Number of bytes in pixels array
     * @param width Frame width
     * @param height Frame height
     * @return Vector of detections
     */
    [[nodiscard]] std::vector<Detection> detect(
        const uint8_t* pixels,
        size_t pixelCount,
        int width,
        int height
    );

    /**
     * @brief Get the last inference time in milliseconds
     */
    [[nodiscard]] float getLastInferenceTimeMs() const noexcept;

    /**
     * @brief Update configuration (may require model reload)
     */
    void setConfig(const InferenceConfig& config);

    /**
     * @brief Get current configuration
     */
    [[nodiscard]] const InferenceConfig& getConfig() const noexcept;

private:
    /**
     * @brief Preprocess image: resize, convert BGRA->RGB, normalize to 0-1
     * @param pixels Raw BGRA pixel data
     * @param pixelCount Number of bytes
     * @param srcWidth Source image width
     * @param srcHeight Source image height
     * @return Preprocessed tensor data (CHW format, RGB, normalized)
     */
    [[nodiscard]] std::vector<float> preprocess(
        const uint8_t* pixels,
        size_t pixelCount,
        int srcWidth,
        int srcHeight
    );

    /**
     * @brief Post-process YOLO output tensors
     * @param outputTensor Raw output from model
     * @param scaleX X scale factor for converting back to original coords
     * @param scaleY Y scale factor for converting back to original coords
     * @return Detections after filtering and NMS
     */
    [[nodiscard]] std::vector<Detection> postprocess(
        const float* outputData,
        size_t outputSize,
        float scaleX,
        float scaleY
    );

    /**
     * @brief Apply Non-Maximum Suppression to remove duplicate detections
     * @param detections Input detections (will be modified)
     * @return Filtered detections
     */
    [[nodiscard]] std::vector<Detection> applyNMS(std::vector<Detection>& detections);

    /**
     * @brief Initialize ONNX Runtime session options
     */
    void setupSessionOptions();

    /**
     * @brief Parse model input/output information
     */
    void parseModelInfo();

private:
    // Configuration
    InferenceConfig m_config;

    // ONNX Runtime components
    std::unique_ptr<Ort::Env> m_env;
    std::unique_ptr<Ort::SessionOptions> m_sessionOptions;
    std::unique_ptr<Ort::Session> m_session;
    Ort::MemoryInfo m_memoryInfo;

    // Model metadata
    std::vector<const char*> m_inputNames;
    std::vector<const char*> m_outputNames;
    std::vector<std::string> m_inputNamesStorage;
    std::vector<std::string> m_outputNamesStorage;
    std::vector<int64_t> m_inputShape;
    std::vector<int64_t> m_outputShape;

    // State
    bool m_modelLoaded = false;
    float m_lastInferenceTimeMs = 0.0f;

    // Number of classes in YOLO model (typically 80 for COCO, or custom)
    int m_numClasses = 80;

    // Output format detection (YOLOv5 vs YOLOv8 have different output formats)
    bool m_isYoloV8Format = false;
};

} // namespace sunone
