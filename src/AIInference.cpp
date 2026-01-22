#include "AIInference.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <cmath>
#include <numeric>
#include <iostream>

namespace sunone {

AIInference::AIInference(const InferenceConfig& config)
    : m_config(config)
    , m_memoryInfo(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault))
{
    // Initialize ONNX Runtime environment
    m_env = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "SunoneAI");
    m_sessionOptions = std::make_unique<Ort::SessionOptions>();
    setupSessionOptions();
}

AIInference::~AIInference() = default;

AIInference::AIInference(AIInference&&) noexcept = default;
AIInference& AIInference::operator=(AIInference&&) noexcept = default;

void AIInference::setupSessionOptions() {
    // Optimize for inference
    m_sessionOptions->SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    m_sessionOptions->SetIntraOpNumThreads(4);
    m_sessionOptions->SetInterOpNumThreads(4);

    if (m_config.useGPU) {
        try {
            // Try DirectML first (Windows)
            #ifdef _WIN32
            OrtSessionOptionsAppendExecutionProvider_DML(*m_sessionOptions, m_config.deviceId);
            std::cout << "[AIInference] Using DirectML GPU acceleration\n";
            #endif
        } catch (const Ort::Exception& e) {
            std::cerr << "[AIInference] DirectML not available: " << e.what() << "\n";
            
            try {
                // Fallback to CUDA
                OrtCUDAProviderOptions cudaOptions;
                cudaOptions.device_id = m_config.deviceId;
                m_sessionOptions->AppendExecutionProvider_CUDA(cudaOptions);
                std::cout << "[AIInference] Using CUDA GPU acceleration\n";
            } catch (const Ort::Exception& e2) {
                std::cerr << "[AIInference] CUDA not available: " << e2.what() << "\n";
                std::cerr << "[AIInference] Falling back to CPU\n";
            }
        }
    }
}

bool AIInference::loadModel() {
    if (m_config.modelPath.empty()) {
        std::cerr << "[AIInference] Model path is empty\n";
        return false;
    }

    try {
        // Convert path to wide string for Windows
        #ifdef _WIN32
        std::wstring widePath(m_config.modelPath.begin(), m_config.modelPath.end());
        m_session = std::make_unique<Ort::Session>(*m_env, widePath.c_str(), *m_sessionOptions);
        #else
        m_session = std::make_unique<Ort::Session>(*m_env, m_config.modelPath.c_str(), *m_sessionOptions);
        #endif

        parseModelInfo();
        m_modelLoaded = true;
        std::cout << "[AIInference] Model loaded successfully: " << m_config.modelPath << "\n";
        return true;
    } catch (const Ort::Exception& e) {
        std::cerr << "[AIInference] Failed to load model: " << e.what() << "\n";
        m_modelLoaded = false;
        return false;
    }
}

void AIInference::parseModelInfo() {
    Ort::AllocatorWithDefaultOptions allocator;

    // Get input info
    size_t numInputs = m_session->GetInputCount();
    m_inputNamesStorage.clear();
    m_inputNames.clear();

    for (size_t i = 0; i < numInputs; ++i) {
        auto inputName = m_session->GetInputNameAllocated(i, allocator);
        m_inputNamesStorage.push_back(inputName.get());
        
        auto typeInfo = m_session->GetInputTypeInfo(i);
        auto tensorInfo = typeInfo.GetTensorTypeAndShapeInfo();
        m_inputShape = tensorInfo.GetShape();
    }

    for (const auto& name : m_inputNamesStorage) {
        m_inputNames.push_back(name.c_str());
    }

    // Get output info
    size_t numOutputs = m_session->GetOutputCount();
    m_outputNamesStorage.clear();
    m_outputNames.clear();

    for (size_t i = 0; i < numOutputs; ++i) {
        auto outputName = m_session->GetOutputNameAllocated(i, allocator);
        m_outputNamesStorage.push_back(outputName.get());
        
        auto typeInfo = m_session->GetOutputTypeInfo(i);
        auto tensorInfo = typeInfo.GetTensorTypeAndShapeInfo();
        m_outputShape = tensorInfo.GetShape();
    }

    for (const auto& name : m_outputNamesStorage) {
        m_outputNames.push_back(name.c_str());
    }

    // Detect YOLO format based on output shape
    // YOLOv5: [1, num_detections, 85] (x,y,w,h,conf + 80 classes)
    // YOLOv8: [1, 84, num_detections] (x,y,w,h + 80 classes, transposed)
    if (m_outputShape.size() >= 3) {
        if (m_outputShape[1] < m_outputShape[2]) {
            m_isYoloV8Format = true;
            m_numClasses = static_cast<int>(m_outputShape[1]) - 4; // x,y,w,h
        } else {
            m_isYoloV8Format = false;
            m_numClasses = static_cast<int>(m_outputShape[2]) - 5; // x,y,w,h,conf
        }
    }

    std::cout << "[AIInference] Model info parsed:\n"
              << "  Input shape: [";
    for (size_t i = 0; i < m_inputShape.size(); ++i) {
        std::cout << m_inputShape[i] << (i < m_inputShape.size() - 1 ? ", " : "");
    }
    std::cout << "]\n  Output shape: [";
    for (size_t i = 0; i < m_outputShape.size(); ++i) {
        std::cout << m_outputShape[i] << (i < m_outputShape.size() - 1 ? ", " : "");
    }
    std::cout << "]\n  Format: " << (m_isYoloV8Format ? "YOLOv8" : "YOLOv5")
              << "\n  Classes: " << m_numClasses << "\n";
}

bool AIInference::isReady() const noexcept {
    return m_modelLoaded && m_session != nullptr;
}

std::vector<Detection> AIInference::detect(const FrameData& frame) {
    return detect(
        std::span<const uint8_t>(frame.pixels),
        frame.width,
        frame.height
    );
}

std::vector<Detection> AIInference::detect(
    std::span<const uint8_t> pixels,
    int width,
    int height)
{
    if (!isReady()) {
        return {};
    }

    auto startTime = std::chrono::high_resolution_clock::now();

    // Preprocess image
    std::vector<float> inputTensor = preprocess(pixels, width, height);

    // Create input tensor
    std::vector<int64_t> inputShape = {1, 3, m_config.inputHeight, m_config.inputWidth};
    Ort::Value inputOrtTensor = Ort::Value::CreateTensor<float>(
        m_memoryInfo,
        inputTensor.data(),
        inputTensor.size(),
        inputShape.data(),
        inputShape.size()
    );

    // Run inference
    std::vector<Ort::Value> outputTensors;
    try {
        outputTensors = m_session->Run(
            Ort::RunOptions{nullptr},
            m_inputNames.data(),
            &inputOrtTensor,
            1,
            m_outputNames.data(),
            m_outputNames.size()
        );
    } catch (const Ort::Exception& e) {
        std::cerr << "[AIInference] Inference failed: " << e.what() << "\n";
        return {};
    }

    // Get output data
    float* outputData = outputTensors[0].GetTensorMutableData<float>();
    auto outputInfo = outputTensors[0].GetTensorTypeAndShapeInfo();
    auto outputShape = outputInfo.GetShape();
    
    size_t outputSize = 1;
    for (auto dim : outputShape) {
        outputSize *= static_cast<size_t>(dim);
    }

    // Calculate scale factors for converting back to original image coordinates
    float scaleX = static_cast<float>(width) / m_config.inputWidth;
    float scaleY = static_cast<float>(height) / m_config.inputHeight;

    // Post-process
    std::vector<Detection> detections = postprocess(outputData, outputSize, scaleX, scaleY);

    auto endTime = std::chrono::high_resolution_clock::now();
    m_lastInferenceTimeMs = std::chrono::duration<float, std::milli>(endTime - startTime).count();

    return detections;
}

std::vector<float> AIInference::preprocess(
    std::span<const uint8_t> pixels,
    int srcWidth,
    int srcHeight)
{
    const int dstWidth = m_config.inputWidth;
    const int dstHeight = m_config.inputHeight;
    const int channels = 3; // RGB

    std::vector<float> tensor(channels * dstHeight * dstWidth);

    // Scale factors
    float scaleX = static_cast<float>(srcWidth) / dstWidth;
    float scaleY = static_cast<float>(srcHeight) / dstHeight;

    // Resize and convert BGRA -> RGB, normalize to 0-1
    // Using nearest-neighbor interpolation for speed
    for (int y = 0; y < dstHeight; ++y) {
        int srcY = static_cast<int>(y * scaleY);
        srcY = std::min(srcY, srcHeight - 1);

        for (int x = 0; x < dstWidth; ++x) {
            int srcX = static_cast<int>(x * scaleX);
            srcX = std::min(srcX, srcWidth - 1);

            int srcIdx = (srcY * srcWidth + srcX) * 4; // BGRA format

            // BGRA to RGB conversion + normalization
            // CHW format: all R values, then all G values, then all B values
            int pixelIdx = y * dstWidth + x;
            
            tensor[0 * dstHeight * dstWidth + pixelIdx] = pixels[srcIdx + 2] / 255.0f; // R
            tensor[1 * dstHeight * dstWidth + pixelIdx] = pixels[srcIdx + 1] / 255.0f; // G
            tensor[2 * dstHeight * dstWidth + pixelIdx] = pixels[srcIdx + 0] / 255.0f; // B
        }
    }

    return tensor;
}

std::vector<Detection> AIInference::postprocess(
    const float* outputData,
    size_t outputSize,
    float scaleX,
    float scaleY)
{
    std::vector<Detection> detections;
    
    if (m_isYoloV8Format) {
        // YOLOv8 format: [1, 4+num_classes, num_detections]
        // Need to transpose to [1, num_detections, 4+num_classes]
        int numFeatures = 4 + m_numClasses;
        int numDetections = static_cast<int>(m_outputShape[2]);

        for (int i = 0; i < numDetections; ++i) {
            // Get x, y, w, h
            float x = outputData[0 * numDetections + i];
            float y = outputData[1 * numDetections + i];
            float w = outputData[2 * numDetections + i];
            float h = outputData[3 * numDetections + i];

            // Find best class
            float maxScore = 0.0f;
            int bestClassId = 0;
            for (int c = 0; c < m_numClasses; ++c) {
                float score = outputData[(4 + c) * numDetections + i];
                if (score > maxScore) {
                    maxScore = score;
                    bestClassId = c;
                }
            }

            if (maxScore >= m_config.confidenceThreshold) {
                Detection det;
                det.x = x * scaleX;
                det.y = y * scaleY;
                det.width = w * scaleX;
                det.height = h * scaleY;
                det.classId = bestClassId;
                det.confidence = maxScore;
                detections.push_back(det);
            }
        }
    } else {
        // YOLOv5 format: [1, num_detections, 5+num_classes]
        // Each row: [x, y, w, h, obj_conf, class_scores...]
        int numFeatures = 5 + m_numClasses;
        int numDetections = static_cast<int>(m_outputShape[1]);

        for (int i = 0; i < numDetections; ++i) {
            const float* row = outputData + i * numFeatures;
            
            float objConf = row[4];
            if (objConf < m_config.confidenceThreshold) {
                continue;
            }

            // Find best class
            float maxScore = 0.0f;
            int bestClassId = 0;
            for (int c = 0; c < m_numClasses; ++c) {
                float score = row[5 + c] * objConf;
                if (score > maxScore) {
                    maxScore = score;
                    bestClassId = c;
                }
            }

            if (maxScore >= m_config.confidenceThreshold) {
                Detection det;
                det.x = row[0] * scaleX;
                det.y = row[1] * scaleY;
                det.width = row[2] * scaleX;
                det.height = row[3] * scaleY;
                det.classId = bestClassId;
                det.confidence = maxScore;
                detections.push_back(det);
            }
        }
    }

    return applyNMS(detections);
}

std::vector<Detection> AIInference::applyNMS(std::vector<Detection>& detections) {
    if (detections.empty()) {
        return {};
    }

    // Sort by confidence (descending)
    std::sort(detections.begin(), detections.end(),
        [](const Detection& a, const Detection& b) {
            return a.confidence > b.confidence;
        });

    std::vector<bool> suppressed(detections.size(), false);
    std::vector<Detection> result;

    for (size_t i = 0; i < detections.size(); ++i) {
        if (suppressed[i]) {
            continue;
        }

        result.push_back(detections[i]);

        for (size_t j = i + 1; j < detections.size(); ++j) {
            if (suppressed[j]) {
                continue;
            }

            // Only compare detections of the same class
            if (detections[i].classId != detections[j].classId) {
                continue;
            }

            float iouVal = detections[i].iou(detections[j]);
            if (iouVal > m_config.nmsThreshold) {
                suppressed[j] = true;
            }
        }
    }

    return result;
}

float AIInference::getLastInferenceTimeMs() const noexcept {
    return m_lastInferenceTimeMs;
}

void AIInference::setConfig(const InferenceConfig& config) {
    bool needReload = (config.modelPath != m_config.modelPath) ||
                      (config.useGPU != m_config.useGPU) ||
                      (config.deviceId != m_config.deviceId);
    
    m_config = config;

    if (needReload && m_modelLoaded) {
        m_session.reset();
        m_sessionOptions = std::make_unique<Ort::SessionOptions>();
        setupSessionOptions();
        loadModel();
    }
}

const InferenceConfig& AIInference::getConfig() const noexcept {
    return m_config;
}

} // namespace sunone
