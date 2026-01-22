#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>
#include <CommCtrl.h>
#include <string>
#include <functional>
#include <vector>

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#include "Config.h"

namespace sunone {

// Callback types
using StartCallback = std::function<void(const std::string& modelPath)>;
using StopCallback = std::function<void()>;
using SettingsCallback = std::function<void(const AppSettings&)>;

/**
 * @brief Professional configuration GUI with dark theme
 */
class GUI {
public:
    GUI();
    ~GUI();

    bool create();
    void destroy();
    bool processMessages();
    void update(float fps, int detections, bool aimActive);

    // Callbacks
    void setOnStart(StartCallback cb) { m_onStart = cb; }
    void setOnStop(StopCallback cb) { m_onStop = cb; }
    void setOnSettingsChanged(SettingsCallback cb) { m_onSettings = cb; }

    // Getters
    HWND getHandle() const { return m_hwnd; }
    const AppSettings& getSettings() const { return m_settings; }
    std::string getModelPath() const;
    bool isRunning() const { return m_isRunning; }

private:
    void createControls();
    void applyDarkTheme();
    void updateSettingsFromControls();
    void loadModelDialog();

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK DarkEditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR);

private:
    HWND m_hwnd = nullptr;
    HBRUSH m_darkBrush = nullptr;
    HBRUSH m_accentBrush = nullptr;
    HFONT m_font = nullptr;
    HFONT m_titleFont = nullptr;

    // Controls
    HWND m_modelPathEdit = nullptr;
    HWND m_browseBtn = nullptr;
    HWND m_startBtn = nullptr;
    HWND m_stopBtn = nullptr;

    // Settings controls
    HWND m_enabledCheck = nullptr;
    HWND m_fovSlider = nullptr;
    HWND m_fovLabel = nullptr;
    HWND m_smoothSlider = nullptr;
    HWND m_smoothLabel = nullptr;
    HWND m_speedSlider = nullptr;
    HWND m_speedLabel = nullptr;
    HWND m_showOverlayCheck = nullptr;
    HWND m_showFovCheck = nullptr;
    HWND m_showDetectionsCheck = nullptr;

    // Status
    HWND m_statusLabel = nullptr;
    HWND m_fpsLabel = nullptr;
    HWND m_detectionsLabel = nullptr;

    // State
    AppSettings m_settings;
    bool m_isRunning = false;
    std::string m_modelPath;

    // Callbacks
    StartCallback m_onStart;
    StopCallback m_onStop;
    SettingsCallback m_onSettings;

    // Control IDs
    enum ControlID {
        ID_MODEL_PATH = 1001,
        ID_BROWSE,
        ID_START,
        ID_STOP,
        ID_ENABLED,
        ID_FOV_SLIDER,
        ID_SMOOTH_SLIDER,
        ID_SPEED_SLIDER,
        ID_SHOW_OVERLAY,
        ID_SHOW_FOV,
        ID_SHOW_DETECTIONS
    };
};

} // namespace sunone
