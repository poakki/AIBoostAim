#include "GUI.h"
#include <commdlg.h>
#include <shlobj.h>
#include <windowsx.h>
#include <dwmapi.h>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")

namespace sunone {

// Dark theme colors
constexpr COLORREF COLOR_BG = RGB(18, 18, 24);
constexpr COLORREF COLOR_BG_LIGHT = RGB(28, 28, 36);
constexpr COLORREF COLOR_ACCENT = RGB(0, 212, 255);
constexpr COLORREF COLOR_ACCENT_DARK = RGB(0, 150, 180);
constexpr COLORREF COLOR_TEXT = RGB(255, 255, 255);
constexpr COLORREF COLOR_TEXT_DIM = RGB(160, 160, 170);
constexpr COLORREF COLOR_SUCCESS = RGB(0, 255, 128);
constexpr COLORREF COLOR_ERROR = RGB(255, 80, 80);
constexpr COLORREF COLOR_WARNING = RGB(255, 200, 0);

GUI::GUI() {
    InitCommonControls();
}

GUI::~GUI() {
    destroy();
}

bool GUI::create() {
    // Register window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"SunoneGUI";
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    // Create brushes
    m_darkBrush = CreateSolidBrush(COLOR_BG);
    m_accentBrush = CreateSolidBrush(COLOR_ACCENT);

    // Create fonts
    m_font = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    
    m_titleFont = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    // Calculate window size and center
    int winWidth = 480;
    int winHeight = 620;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenW - winWidth) / 2;
    int posY = (screenH - winHeight) / 2;

    // Create main window
    m_hwnd = CreateWindowExW(
        0,
        L"SunoneGUI",
        L"⚡ SUNONE AIMBOT",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winWidth, winHeight,
        nullptr, nullptr, GetModuleHandle(nullptr), this
    );

    if (!m_hwnd) return false;

    createControls();
    applyDarkTheme();

    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);

    return true;
}

void GUI::createControls() {
    int x = 20;
    int y = 20;
    int w = 420;
    int h = 24;
    int spacing = 35;

    // ===== HEADER =====
    CreateWindowW(L"STATIC", L"◢ SUNONE AIMBOT ◣",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        x, y, w, 36, m_hwnd, nullptr, nullptr, nullptr);
    y += 50;

    // Separator
    CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
        x, y, w, 2, m_hwnd, nullptr, nullptr, nullptr);
    y += 15;

    // ===== MODEL SECTION =====
    CreateWindowW(L"STATIC", L"📁 MODEL",
        WS_CHILD | WS_VISIBLE,
        x, y, 100, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 28;

    m_modelPathEdit = CreateWindowW(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        x, y, w - 90, h + 4, m_hwnd, (HMENU)ID_MODEL_PATH, nullptr, nullptr);
    
    m_browseBtn = CreateWindowW(L"BUTTON", L"Browse",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x + w - 80, y, 80, h + 4, m_hwnd, (HMENU)ID_BROWSE, nullptr, nullptr);
    y += spacing + 10;

    // Start/Stop buttons
    m_startBtn = CreateWindowW(L"BUTTON", L"▶ START",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        x, y, (w - 10) / 2, 36, m_hwnd, (HMENU)ID_START, nullptr, nullptr);
    
    m_stopBtn = CreateWindowW(L"BUTTON", L"⏹ STOP",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_DISABLED,
        x + (w + 10) / 2, y, (w - 10) / 2, 36, m_hwnd, (HMENU)ID_STOP, nullptr, nullptr);
    y += 55;

    // Separator
    CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
        x, y, w, 2, m_hwnd, nullptr, nullptr, nullptr);
    y += 15;

    // ===== AIMBOT SETTINGS =====
    CreateWindowW(L"STATIC", L"🎯 AIMBOT SETTINGS",
        WS_CHILD | WS_VISIBLE,
        x, y, 200, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 30;

    // Enabled checkbox
    m_enabledCheck = CreateWindowW(L"BUTTON", L"Enable Aimbot (F1)",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        x, y, 200, h, m_hwnd, (HMENU)ID_ENABLED, nullptr, nullptr);
    y += spacing;

    // FOV Slider
    CreateWindowW(L"STATIC", L"FOV Radius:",
        WS_CHILD | WS_VISIBLE,
        x, y, 100, h, m_hwnd, nullptr, nullptr, nullptr);
    m_fovLabel = CreateWindowW(L"STATIC", L"200 px",
        WS_CHILD | WS_VISIBLE | SS_RIGHT,
        x + w - 70, y, 70, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 22;

    m_fovSlider = CreateWindowW(TRACKBAR_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
        x, y, w, 25, m_hwnd, (HMENU)ID_FOV_SLIDER, nullptr, nullptr);
    SendMessage(m_fovSlider, TBM_SETRANGE, TRUE, MAKELPARAM(50, 400));
    SendMessage(m_fovSlider, TBM_SETPOS, TRUE, 200);
    y += 35;

    // Smoothing Slider
    CreateWindowW(L"STATIC", L"Smoothing:",
        WS_CHILD | WS_VISIBLE,
        x, y, 100, h, m_hwnd, nullptr, nullptr, nullptr);
    m_smoothLabel = CreateWindowW(L"STATIC", L"30%",
        WS_CHILD | WS_VISIBLE | SS_RIGHT,
        x + w - 70, y, 70, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 22;

    m_smoothSlider = CreateWindowW(TRACKBAR_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
        x, y, w, 25, m_hwnd, (HMENU)ID_SMOOTH_SLIDER, nullptr, nullptr);
    SendMessage(m_smoothSlider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessage(m_smoothSlider, TBM_SETPOS, TRUE, 30);
    y += 35;

    // Speed Slider
    CreateWindowW(L"STATIC", L"Aim Speed:",
        WS_CHILD | WS_VISIBLE,
        x, y, 100, h, m_hwnd, nullptr, nullptr, nullptr);
    m_speedLabel = CreateWindowW(L"STATIC", L"1.0x",
        WS_CHILD | WS_VISIBLE | SS_RIGHT,
        x + w - 70, y, 70, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 22;

    m_speedSlider = CreateWindowW(TRACKBAR_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS,
        x, y, w, 25, m_hwnd, (HMENU)ID_SPEED_SLIDER, nullptr, nullptr);
    SendMessage(m_speedSlider, TBM_SETRANGE, TRUE, MAKELPARAM(1, 30));
    SendMessage(m_speedSlider, TBM_SETPOS, TRUE, 10);
    y += 45;

    // Separator
    CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
        x, y, w, 2, m_hwnd, nullptr, nullptr, nullptr);
    y += 15;

    // ===== VISUAL SETTINGS =====
    CreateWindowW(L"STATIC", L"👁 VISUAL SETTINGS",
        WS_CHILD | WS_VISIBLE,
        x, y, 200, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 30;

    m_showOverlayCheck = CreateWindowW(L"BUTTON", L"Show Overlay (F2)",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        x, y, 200, h, m_hwnd, (HMENU)ID_SHOW_OVERLAY, nullptr, nullptr);
    Button_SetCheck(m_showOverlayCheck, BST_CHECKED);
    y += spacing - 5;

    m_showFovCheck = CreateWindowW(L"BUTTON", L"Show FOV Circle",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        x, y, 200, h, m_hwnd, (HMENU)ID_SHOW_FOV, nullptr, nullptr);
    Button_SetCheck(m_showFovCheck, BST_CHECKED);
    y += spacing - 5;

    m_showDetectionsCheck = CreateWindowW(L"BUTTON", L"Show Detections",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        x, y, 200, h, m_hwnd, (HMENU)ID_SHOW_DETECTIONS, nullptr, nullptr);
    Button_SetCheck(m_showDetectionsCheck, BST_CHECKED);
    y += 45;

    // Separator
    CreateWindowW(L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
        x, y, w, 2, m_hwnd, nullptr, nullptr, nullptr);
    y += 15;

    // ===== STATUS =====
    CreateWindowW(L"STATIC", L"📊 STATUS",
        WS_CHILD | WS_VISIBLE,
        x, y, 100, h, m_hwnd, nullptr, nullptr, nullptr);
    y += 28;

    m_statusLabel = CreateWindowW(L"STATIC", L"⏸ Stopped",
        WS_CHILD | WS_VISIBLE,
        x, y, 150, h, m_hwnd, nullptr, nullptr, nullptr);
    
    m_fpsLabel = CreateWindowW(L"STATIC", L"FPS: --",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        x + 150, y, 100, h, m_hwnd, nullptr, nullptr, nullptr);
    
    m_detectionsLabel = CreateWindowW(L"STATIC", L"Targets: --",
        WS_CHILD | WS_VISIBLE | SS_RIGHT,
        x + 280, y, 140, h, m_hwnd, nullptr, nullptr, nullptr);

    // Apply font to all controls
    EnumChildWindows(m_hwnd, [](HWND hwnd, LPARAM lParam) -> BOOL {
        SendMessage(hwnd, WM_SETFONT, lParam, TRUE);
        return TRUE;
    }, (LPARAM)m_font);
}

void GUI::applyDarkTheme() {
    // Enable dark mode for title bar (Windows 10+)
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(m_hwnd, 20, &darkMode, sizeof(darkMode));
}

void GUI::destroy() {
    if (m_font) { DeleteObject(m_font); m_font = nullptr; }
    if (m_titleFont) { DeleteObject(m_titleFont); m_titleFont = nullptr; }
    if (m_darkBrush) { DeleteObject(m_darkBrush); m_darkBrush = nullptr; }
    if (m_accentBrush) { DeleteObject(m_accentBrush); m_accentBrush = nullptr; }
    if (m_hwnd) { DestroyWindow(m_hwnd); m_hwnd = nullptr; }
}

bool GUI::processMessages() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return true;
}

void GUI::update(float fps, int detections, bool aimActive) {
    // Update FPS
    wchar_t buf[64];
    swprintf_s(buf, L"FPS: %.1f", fps);
    SetWindowTextW(m_fpsLabel, buf);

    // Update detections
    swprintf_s(buf, L"Targets: %d", detections);
    SetWindowTextW(m_detectionsLabel, buf);

    // Update status
    if (m_isRunning) {
        if (aimActive) {
            SetWindowTextW(m_statusLabel, L"🎯 Aiming...");
        } else {
            SetWindowTextW(m_statusLabel, L"▶ Running");
        }
    }
}

void GUI::updateSettingsFromControls() {
    m_settings.enabled = Button_GetCheck(m_enabledCheck) == BST_CHECKED;
    m_settings.fovRadius = (float)SendMessage(m_fovSlider, TBM_GETPOS, 0, 0);
    m_settings.smoothing = (float)SendMessage(m_smoothSlider, TBM_GETPOS, 0, 0) / 100.0f;
    m_settings.aimSpeed = (float)SendMessage(m_speedSlider, TBM_GETPOS, 0, 0) / 10.0f;
    m_settings.showOverlay = Button_GetCheck(m_showOverlayCheck) == BST_CHECKED;
    m_settings.showFOV = Button_GetCheck(m_showFovCheck) == BST_CHECKED;
    m_settings.showDetections = Button_GetCheck(m_showDetectionsCheck) == BST_CHECKED;

    // Update labels
    wchar_t buf[32];
    swprintf_s(buf, L"%d px", (int)m_settings.fovRadius);
    SetWindowTextW(m_fovLabel, buf);

    swprintf_s(buf, L"%d%%", (int)(m_settings.smoothing * 100));
    SetWindowTextW(m_smoothLabel, buf);

    swprintf_s(buf, L"%.1fx", m_settings.aimSpeed);
    SetWindowTextW(m_speedLabel, buf);

    if (m_onSettings) {
        m_onSettings(m_settings);
    }
}

void GUI::loadModelDialog() {
    // First try folder selection for Roboflow exports
    IFileDialog* pfd;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pfd)))) {
        DWORD options;
        pfd->GetOptions(&options);
        pfd->SetOptions(options | FOS_PICKFOLDERS);
        pfd->SetTitle(L"Select Roboflow Model Folder (or Cancel for file)");
        
        if (SUCCEEDED(pfd->Show(m_hwnd))) {
            IShellItem* psi;
            if (SUCCEEDED(pfd->GetResult(&psi))) {
                PWSTR path;
                if (SUCCEEDED(psi->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                    SetWindowTextW(m_modelPathEdit, path);
                    CoTaskMemFree(path);
                }
                psi->Release();
            }
        } else {
            // User cancelled folder, try file
            pfd->Release();
            
            OPENFILENAMEW ofn = {};
            wchar_t fileName[MAX_PATH] = L"";
            
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = m_hwnd;
            ofn.lpstrFilter = L"ONNX Models (*.onnx)\0*.onnx\0All Files (*.*)\0*.*\0";
            ofn.lpstrFile = fileName;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrTitle = L"Select ONNX Model";
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
            
            if (GetOpenFileNameW(&ofn)) {
                SetWindowTextW(m_modelPathEdit, fileName);
            }
            return;
        }
        pfd->Release();
    }
}

std::string GUI::getModelPath() const {
    wchar_t buf[MAX_PATH];
    GetWindowTextW(m_modelPathEdit, buf, MAX_PATH);
    
    int len = WideCharToMultiByte(CP_UTF8, 0, buf, -1, nullptr, 0, nullptr, nullptr);
    std::string result(len - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, buf, -1, result.data(), len, nullptr, nullptr);
    return result;
}

LRESULT CALLBACK GUI::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GUI* gui = reinterpret_cast<GUI*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_CREATE: {
        auto cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, COLOR_TEXT);
        SetBkColor(hdc, COLOR_BG);
        if (gui) return (LRESULT)gui->m_darkBrush;
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (gui) FillRect(hdc, &rc, gui->m_darkBrush);
        return 1;
    }

    case WM_HSCROLL: {
        if (gui) gui->updateSettingsFromControls();
        return 0;
    }

    case WM_COMMAND: {
        if (!gui) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        switch (id) {
        case ID_BROWSE:
            gui->loadModelDialog();
            break;

        case ID_START:
            if (gui->m_onStart) {
                std::string path = gui->getModelPath();
                if (!path.empty()) {
                    gui->m_isRunning = true;
                    EnableWindow(gui->m_startBtn, FALSE);
                    EnableWindow(gui->m_stopBtn, TRUE);
                    SetWindowTextW(gui->m_statusLabel, L"⏳ Loading...");
                    gui->m_onStart(path);
                }
            }
            break;

        case ID_STOP:
            if (gui->m_onStop) {
                gui->m_isRunning = false;
                EnableWindow(gui->m_startBtn, TRUE);
                EnableWindow(gui->m_stopBtn, FALSE);
                SetWindowTextW(gui->m_statusLabel, L"⏸ Stopped");
                gui->m_onStop();
            }
            break;

        case ID_ENABLED:
        case ID_SHOW_OVERLAY:
        case ID_SHOW_FOV:
        case ID_SHOW_DETECTIONS:
            gui->updateSettingsFromControls();
            break;
        }
        return 0;
    }

    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

} // namespace sunone
