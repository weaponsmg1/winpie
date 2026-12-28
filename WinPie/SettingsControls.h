#pragma once

#include "Types.h"
#include "d2d1.h"
#include "dwrite.h"
#include "functional"

struct FluentPalette
{
    bool isLight = false;
    ColorRGBA accent;
    ColorRGBA cardFill;
    ColorRGBA cardHover;
    ColorRGBA cardBorder;
    ColorRGBA controlFill;
    ColorRGBA controlHover;
    ColorRGBA textPrimary;
    ColorRGBA textSecondary;
    ColorRGBA sidebarActive;

    static FluentPalette FromSystem();
};

struct UiHitBox
{
    D2D1_RECT_F rect = {};
    int id = 0;
    int subId = 0;
    std::function<void()> onClick;
};

struct UiSliderBox
{
    D2D1_RECT_F trackRect = {};
    float minVal = 0.0f;
    float maxVal = 1.0f;
    std::function<void(float)> onChange;
};

namespace FluentUI
{
    bool PtInRectF(D2D1_POINT_2F pt, D2D1_RECT_F rc);

    void DrawCard(ID2D1RenderTarget* rt, D2D1_RECT_F rc, const FluentPalette& pal, bool hover = false);
    void DrawButton(ID2D1RenderTarget* rt, IDWriteTextFormat* font, D2D1_RECT_F rc,
        const std::wstring& text, const FluentPalette& pal, bool primary, bool hover);
    void DrawToggle(ID2D1RenderTarget* rt, D2D1_RECT_F rc, bool on, const FluentPalette& pal, bool hover);
    void DrawSlider(ID2D1RenderTarget* rt, D2D1_RECT_F trackRc, float val, float minV, float maxV,
        const FluentPalette& pal, bool active);
    void DrawColorSwatch(ID2D1RenderTarget* rt, D2D1_RECT_F rc, const ColorRGBA& col,
        const FluentPalette& pal, bool hover);

    bool PickColorDialog(HWND owner, ColorRGBA& inOutColor);
    bool OpenFileDialog(HWND owner, const wchar_t* filter, std::wstring& outPath);
    bool SaveFileDialog(HWND owner, const wchar_t* filter, const wchar_t* defExt,
        const std::wstring& defaultName, std::wstring& outPath);
    bool PickFolderDialog(HWND owner, std::wstring& outFolder);
}
