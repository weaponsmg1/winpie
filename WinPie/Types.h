#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

#include "windows.h"
#include "d2d1_1.h"
#include "string"
#include "vector"
#include "unordered_map"
#include "cstdint"
#include "cmath"
#include "algorithm"

struct ColorRGBA
{
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;

    D2D1_COLOR_F ToD2D(float alphaMul = 1.0f) const;
    COLORREF ToColorRef() const;
    std::wstring ToHex() const;

    static ColorRGBA FromRGBA(uint8_t R, uint8_t G, uint8_t B, uint8_t A = 255);
    static ColorRGBA FromColorRef(COLORREF c, float alpha = 1.0f);
    static ColorRGBA Lerp(const ColorRGBA& a, const ColorRGBA& b, float t);
    static ColorRGBA FromHex(const std::wstring& hex, ColorRGBA fallback = { 0, 0, 0, 1 });
};

enum class MenuMode : int
{
    NodeChain = 0,
    RadialPie = 1
};

enum class OpenPosition : int
{
    AtCursor = 0,
    ScreenCenter = 1
};

enum class IconKind : int
{
    AutoShell = 0,
    WinSystem = 1,
    FluentGlyph = 2,
    CustomFile = 3
};

struct IconRef
{
    IconKind kind = IconKind::AutoShell;
    std::wstring source;
    int index = 0;
};

struct PieTheme
{
    std::wstring id;
    std::wstring name;
    bool isBuiltIn = false;
    bool followSystemTheme = false;
    bool followSystemAccent = true;

    ColorRGBA accentColor;
    ColorRGBA surfaceColor;
    ColorRGBA surfaceHoverColor;
    ColorRGBA centerHubColor;
    ColorRGBA borderColor;
    ColorRGBA textColor;
    ColorRGBA subtextColor;
    ColorRGBA trailColor;
    ColorRGBA wedgeColor;
    ColorRGBA backdropColor;

    float borderWidth = 1.5f;
    float glowIntensity = 0.65f;
    float nodeRadius = 32.0f;
    float hubRadius = 48.0f;
    float ringRadius = 128.0f;
    float trailWidth = 5.0f;

    PieTheme();
};

struct AppSettings
{
    MenuMode mode = MenuMode::NodeChain;
    OpenPosition openPosition = OpenPosition::AtCursor;
    std::wstring activeThemeId = L"win11-fluent-auto";
    std::wstring rootFolder = L"C:\\WinPie";
    UINT hotkeyModifiers = MOD_ALT;
    UINT hotkeyVk = VK_SPACE;
    float animSpeed = 1.0f;
    float menuScale = 1.0f;
    float backdropOpacity = 0.35f;
    bool showWedgeBeam = true;
    bool showLabelsOnNodes = false;
    bool closeOnClickOutside = true;
};

struct PieItem
{
    std::wstring label;
    std::wstring path;
    bool isCategory = false;
    IconRef icon;
};

namespace WinSystemInfo
{
    bool IsSystemLightTheme();
    ColorRGBA GetSystemAccentColor();
    const wchar_t* GetUiFontName();
    const wchar_t* GetIconFontName();
}
