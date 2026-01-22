#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <string>
#include <vector>
#include <functional>
#include <memory>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

#include "Types.h"
#include "Config.h"

namespace sunone {

/**
 * @brief Futuristic overlay window using Direct2D
 */
class Overlay {
public:
    Overlay();
    ~Overlay();

    bool initialize(int width, int height);
    void shutdown();

    void beginFrame();
    void endFrame();

    // Drawing functions
    void drawRect(float x, float y, float w, float h, unsigned int color, float thickness = 2.0f);
    void drawFilledRect(float x, float y, float w, float h, unsigned int color);
    void drawLine(float x1, float y1, float x2, float y2, unsigned int color, float thickness = 1.0f);
    void drawCircle(float cx, float cy, float radius, unsigned int color, float thickness = 2.0f);
    void drawText(const std::wstring& text, float x, float y, unsigned int color, float size = 14.0f);
    
    // Futuristic UI elements
    void drawCrosshair(float cx, float cy, float size, unsigned int color);
    void drawFOVCircle(float cx, float cy, float radius, unsigned int color);
    void drawDetectionBox(const Detection& det, unsigned int color, const std::wstring& label = L"");
    void drawStatusPanel(float x, float y, const AppSettings& settings, float fps, int detectionCount);
    void drawTargetIndicator(float x, float y, unsigned int color);

    // Window management
    bool processMessages();
    HWND getHandle() const { return m_hwnd; }
    bool isVisible() const { return m_visible; }
    void setVisible(bool visible);

private:
    bool createWindow(int width, int height);
    bool createD2DResources();
    void releaseD2DResources();

    ID2D1SolidColorBrush* getBrush(unsigned int color);
    D2D1_COLOR_F toD2DColor(unsigned int color);

private:
    HWND m_hwnd = nullptr;
    int m_width = 0;
    int m_height = 0;
    bool m_visible = true;

    // Direct2D
    ID2D1Factory* m_d2dFactory = nullptr;
    ID2D1HwndRenderTarget* m_renderTarget = nullptr;
    ID2D1SolidColorBrush* m_brush = nullptr;
    
    // DirectWrite
    IDWriteFactory* m_writeFactory = nullptr;
    IDWriteTextFormat* m_textFormat = nullptr;
    IDWriteTextFormat* m_titleFormat = nullptr;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
};

} // namespace sunone
