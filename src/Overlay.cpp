#include "Overlay.h"
#include <cmath>

#pragma comment(lib, "dwmapi.lib")
#include <dwmapi.h>

namespace sunone {

Overlay::Overlay() = default;

Overlay::~Overlay() {
    shutdown();
}

bool Overlay::initialize(int width, int height) {
    m_width = width;
    m_height = height;

    if (!createWindow(width, height)) return false;
    if (!createD2DResources()) return false;

    return true;
}

void Overlay::shutdown() {
    releaseD2DResources();
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
}

bool Overlay::createWindow(int width, int height) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"SunoneOverlay";
    RegisterClassExW(&wc);

    m_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_NOACTIVATE,
        L"SunoneOverlay",
        L"Sunone Overlay",
        WS_POPUP,
        0, 0, width, height,
        nullptr, nullptr, GetModuleHandle(nullptr), this
    );

    if (!m_hwnd) return false;

    // Make window transparent
    SetLayeredWindowAttributes(m_hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    
    // Extend frame into client area for blur effect (optional)
    MARGINS margins = { -1 };
    DwmExtendFrameIntoClientArea(m_hwnd, &margins);

    ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
    UpdateWindow(m_hwnd);

    return true;
}

bool Overlay::createD2DResources() {
    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_d2dFactory);
    if (FAILED(hr)) return false;

    D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
    );

    D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps = D2D1::HwndRenderTargetProperties(
        m_hwnd,
        D2D1::SizeU(m_width, m_height),
        D2D1_PRESENT_OPTIONS_IMMEDIATELY
    );

    hr = m_d2dFactory->CreateHwndRenderTarget(rtProps, hwndProps, &m_renderTarget);
    if (FAILED(hr)) return false;

    hr = m_renderTarget->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1), &m_brush);
    if (FAILED(hr)) return false;

    // Create DirectWrite factory
    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), 
        reinterpret_cast<IUnknown**>(&m_writeFactory));
    if (FAILED(hr)) return false;

    // Create text formats
    m_writeFactory->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14.0f, L"en-us", &m_textFormat);
    
    m_writeFactory->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 18.0f, L"en-us", &m_titleFormat);

    return true;
}

void Overlay::releaseD2DResources() {
    if (m_titleFormat) { m_titleFormat->Release(); m_titleFormat = nullptr; }
    if (m_textFormat) { m_textFormat->Release(); m_textFormat = nullptr; }
    if (m_writeFactory) { m_writeFactory->Release(); m_writeFactory = nullptr; }
    if (m_brush) { m_brush->Release(); m_brush = nullptr; }
    if (m_renderTarget) { m_renderTarget->Release(); m_renderTarget = nullptr; }
    if (m_d2dFactory) { m_d2dFactory->Release(); m_d2dFactory = nullptr; }
}

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        auto cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

bool Overlay::processMessages() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return true;
}

void Overlay::beginFrame() {
    m_renderTarget->BeginDraw();
    m_renderTarget->Clear(D2D1::ColorF(0, 0, 0, 0));
}

void Overlay::endFrame() {
    m_renderTarget->EndDraw();
}

D2D1_COLOR_F Overlay::toD2DColor(unsigned int color) {
    return D2D1::ColorF(
        ((color >> 16) & 0xFF) / 255.0f,  // R
        ((color >> 8) & 0xFF) / 255.0f,   // G
        (color & 0xFF) / 255.0f,          // B
        ((color >> 24) & 0xFF) / 255.0f   // A
    );
}

ID2D1SolidColorBrush* Overlay::getBrush(unsigned int color) {
    m_brush->SetColor(toD2DColor(color));
    return m_brush;
}

void Overlay::drawRect(float x, float y, float w, float h, unsigned int color, float thickness) {
    m_renderTarget->DrawRectangle(D2D1::RectF(x, y, x + w, y + h), getBrush(color), thickness);
}

void Overlay::drawFilledRect(float x, float y, float w, float h, unsigned int color) {
    m_renderTarget->FillRectangle(D2D1::RectF(x, y, x + w, y + h), getBrush(color));
}

void Overlay::drawLine(float x1, float y1, float x2, float y2, unsigned int color, float thickness) {
    m_renderTarget->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), getBrush(color), thickness);
}

void Overlay::drawCircle(float cx, float cy, float radius, unsigned int color, float thickness) {
    m_renderTarget->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), getBrush(color), thickness);
}

void Overlay::drawText(const std::wstring& text, float x, float y, unsigned int color, float size) {
    D2D1_RECT_F rect = D2D1::RectF(x, y, x + 500, y + 50);
    m_renderTarget->DrawTextW(text.c_str(), (UINT32)text.length(), m_textFormat, rect, getBrush(color));
}

void Overlay::drawCrosshair(float cx, float cy, float size, unsigned int color) {
    float s = size;
    float gap = 4.0f;
    
    // Outer frame (futuristic style)
    drawLine(cx - s, cy, cx - gap, cy, color, 2.0f);
    drawLine(cx + gap, cy, cx + s, cy, color, 2.0f);
    drawLine(cx, cy - s, cx, cy - gap, color, 2.0f);
    drawLine(cx, cy + gap, cx, cy + s, color, 2.0f);
    
    // Corner accents
    float corner = s * 0.6f;
    drawLine(cx - s, cy - corner, cx - s, cy - s, color, 1.5f);
    drawLine(cx - s, cy - s, cx - corner, cy - s, color, 1.5f);
    
    drawLine(cx + corner, cy - s, cx + s, cy - s, color, 1.5f);
    drawLine(cx + s, cy - s, cx + s, cy - corner, color, 1.5f);
    
    drawLine(cx + s, cy + corner, cx + s, cy + s, color, 1.5f);
    drawLine(cx + s, cy + s, cx + corner, cy + s, color, 1.5f);
    
    drawLine(cx - corner, cy + s, cx - s, cy + s, color, 1.5f);
    drawLine(cx - s, cy + s, cx - s, cy + corner, color, 1.5f);
}

void Overlay::drawFOVCircle(float cx, float cy, float radius, unsigned int color) {
    // Dashed circle effect
    const int segments = 32;
    const float angleStep = 6.28318f / segments;
    
    for (int i = 0; i < segments; i += 2) {
        float a1 = i * angleStep;
        float a2 = (i + 1) * angleStep;
        float x1 = cx + radius * cosf(a1);
        float y1 = cy + radius * sinf(a1);
        float x2 = cx + radius * cosf(a2);
        float y2 = cy + radius * sinf(a2);
        drawLine(x1, y1, x2, y2, color, 1.5f);
    }
}

void Overlay::drawDetectionBox(const Detection& det, unsigned int color, const std::wstring& label) {
    float x = det.x - det.width / 2;
    float y = det.y - det.height / 2;
    float w = det.width;
    float h = det.height;
    
    // Futuristic corner brackets instead of full box
    float cornerSize = (std::min)(w, h) * 0.25f;
    
    // Top-left
    drawLine(x, y, x + cornerSize, y, color, 2.0f);
    drawLine(x, y, x, y + cornerSize, color, 2.0f);
    
    // Top-right
    drawLine(x + w - cornerSize, y, x + w, y, color, 2.0f);
    drawLine(x + w, y, x + w, y + cornerSize, color, 2.0f);
    
    // Bottom-left
    drawLine(x, y + h - cornerSize, x, y + h, color, 2.0f);
    drawLine(x, y + h, x + cornerSize, y + h, color, 2.0f);
    
    // Bottom-right
    drawLine(x + w, y + h - cornerSize, x + w, y + h, color, 2.0f);
    drawLine(x + w - cornerSize, y + h, x + w, y + h, color, 2.0f);
    
    // Label background
    if (!label.empty()) {
        drawFilledRect(x, y - 20, 100, 18, 0xC0000000);
        drawText(label, x + 4, y - 18, color);
    }
    
    // Confidence bar
    float barWidth = w * det.confidence;
    drawFilledRect(x, y + h + 2, barWidth, 3, color);
    drawRect(x, y + h + 2, w, 3, 0x80FFFFFF, 1.0f);
}

void Overlay::drawTargetIndicator(float x, float y, unsigned int color) {
    // Animated-style target indicator
    float size = 15.0f;
    
    // Diamond shape
    drawLine(x, y - size, x + size, y, color, 2.5f);
    drawLine(x + size, y, x, y + size, color, 2.5f);
    drawLine(x, y + size, x - size, y, color, 2.5f);
    drawLine(x - size, y, x, y - size, color, 2.5f);
    
    // Inner dot
    drawCircle(x, y, 3.0f, color, 2.0f);
}

void Overlay::drawStatusPanel(float x, float y, const AppSettings& settings, float fps, int detectionCount) {
    unsigned int bgColor = 0xD0101020;
    unsigned int borderColor = settings.colorUI;
    unsigned int textColor = 0xFFFFFFFF;
    unsigned int accentColor = settings.colorUI;
    
    float panelW = 220.0f;
    float panelH = 180.0f;
    
    // Panel background with gradient effect (simulated)
    drawFilledRect(x, y, panelW, panelH, bgColor);
    
    // Futuristic border
    drawLine(x, y, x + panelW * 0.3f, y, borderColor, 2.0f);
    drawLine(x + panelW * 0.7f, y, x + panelW, y, borderColor, 2.0f);
    drawLine(x, y, x, y + panelH, borderColor, 2.0f);
    drawLine(x + panelW, y, x + panelW, y + panelH, borderColor, 2.0f);
    drawLine(x, y + panelH, x + panelW, y + panelH, borderColor, 2.0f);
    
    // Title
    drawText(L"◢ SUNONE AIMBOT ◣", x + 20, y + 8, accentColor);
    drawLine(x + 10, y + 30, x + panelW - 10, y + 30, 0x60FFFFFF, 1.0f);
    
    // Status indicators
    float lineY = y + 40;
    float lineH = 22.0f;
    
    // FPS
    std::wstring fpsText = L"FPS: " + std::to_wstring(static_cast<int>(fps));
    drawText(fpsText, x + 15, lineY, textColor);
    lineY += lineH;
    
    // Detections
    std::wstring detText = L"TARGETS: " + std::to_wstring(detectionCount);
    drawText(detText, x + 15, lineY, textColor);
    lineY += lineH;
    
    // Status
    std::wstring statusText = settings.enabled ? L"STATUS: [ACTIVE]" : L"STATUS: [STANDBY]";
    unsigned int statusColor = settings.enabled ? 0xFF00FF00 : 0xFFFFFF00;
    drawText(statusText, x + 15, lineY, statusColor);
    lineY += lineH;
    
    // FOV
    std::wstring fovText = L"FOV: " + std::to_wstring(static_cast<int>(settings.fovRadius)) + L" px";
    drawText(fovText, x + 15, lineY, textColor);
    lineY += lineH;
    
    // Smoothing
    std::wstring smoothText = L"SMOOTH: " + std::to_wstring(static_cast<int>(settings.smoothing * 100)) + L"%";
    drawText(smoothText, x + 15, lineY, textColor);
    lineY += lineH;
    
    // Keybind hint
    drawLine(x + 10, lineY + 5, x + panelW - 10, lineY + 5, 0x40FFFFFF, 1.0f);
    drawText(L"[RMB] Aim | [F1] Toggle", x + 15, lineY + 10, 0xA0FFFFFF);
}

void Overlay::setVisible(bool visible) {
    m_visible = visible;
    ShowWindow(m_hwnd, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
}

} // namespace sunone
