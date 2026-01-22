# SunoneCloneCPP

AI-powered aimbot framework written in C++20 using YOLO object detection via ONNX Runtime.

## Features

- **ONNX Runtime Integration**: Load YOLOv5/v8 models for real-time object detection
- **GPU Acceleration**: DirectML (Windows) and CUDA support
- **Optimized Preprocessing**: Fast BGRA→RGB conversion with nearest-neighbor resize
- **Non-Maximum Suppression**: Built-in NMS for duplicate removal
- **Modular Architecture**: Clean separation of inference, capture, and control

## Project Structure

```
SunoneCloneCPP/
├── CMakeLists.txt          # CMake build configuration
├── README.md               # This file
├── include/
│   ├── Types.h             # Detection, Target, Config structs
│   └── AIInference.h       # AI inference class header
├── src/
│   ├── main.cpp            # Entry point and demo
│   └── AIInference.cpp     # ONNX Runtime implementation
├── models/                 # Place YOLO .onnx models here
└── lib/                    # External libraries
```

## Requirements

- **Compiler**: Visual Studio 2022 (MSVC v143) or GCC 11+
- **CMake**: 3.20+
- **ONNX Runtime**: 1.16+ ([Download](https://github.com/microsoft/onnxruntime/releases))
- **Windows SDK**: 10.0.19041.0+ (for DXGI)

## Build Instructions

### 1. Install ONNX Runtime

Download from [ONNX Runtime Releases](https://github.com/microsoft/onnxruntime/releases):
- For GPU: `onnxruntime-win-x64-gpu-X.X.X.zip`
- For CPU only: `onnxruntime-win-x64-X.X.X.zip`

Extract to a known location (e.g., `C:\onnxruntime`).

### 2. Configure CMake

```powershell
mkdir build
cd build
cmake .. -DONNXRUNTIME_ROOT="C:/onnxruntime"
```

### 3. Build

```powershell
cmake --build . --config Release
```

### 4. Run

```powershell
.\bin\Release\SunoneCloneCPP.exe models\yolov8n.onnx
```

## Usage Example

```cpp
#include "AIInference.h"

// Configure
sunone::InferenceConfig config;
config.modelPath = "models/yolov8n.onnx";
config.inputWidth = 640;
config.inputHeight = 640;
config.confidenceThreshold = 0.5f;
config.useGPU = true;

// Initialize
sunone::AIInference ai(config);
ai.loadModel();

// Detect (frame from DXGI capture)
auto detections = ai.detect(frame);

// Process results
for (const auto& det : detections) {
    // det.x, det.y = center coordinates
    // det.width, det.height = bounding box size
    // det.classId = detected class
    // det.confidence = confidence score
}
```

## Roadmap

- [x] **Step 1**: Screen Capture (DXGI) - *Architecture ready*
- [x] **Step 2**: AI Inference (ONNX Runtime) - *Implemented*
- [x] **Step 3**: Mouse Controller (SendInput + PID) - *Implemented*
- [ ] **Step 4**: Main Loop Integration - *Pending*

## Model Compatibility

Tested with:
- YOLOv5n, YOLOv5s (Ultralytics)
- YOLOv8n, YOLOv8s (Ultralytics)

Export your model to ONNX:
```python
from ultralytics import YOLO
model = YOLO('yolov8n.pt')
model.export(format='onnx', imgsz=640)
```

## License

Educational purposes only. Use responsibly.
