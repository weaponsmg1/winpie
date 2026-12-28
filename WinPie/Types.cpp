#include "Types.h"

D2D1_COLOR_F ColorRGBA::ToD2D(float alphaMul) const
{
    return D2D1::ColorF(r, g, b, std::clamp(a * alphaMul, 0.0f, 1.0f));
}

COLORREF ColorRGBA::ToColorRef() const
{
    return RGB(
        (BYTE)std::clamp((int)std::round(r * 255.0f), 0, 255),
        (BYTE)std::clamp((int)std::round(g * 255.0f), 0, 255),
        (BYTE)std::clamp((int)std::round(b * 255.0f), 0, 255));
}

std::wstring ColorRGBA::ToHex() const
{
    wchar_t buf[16] = {};
    swprintf_s(buf, L"#%02X%02X%02X%02X",
        (int)std::clamp((int)std::round(r * 255.0f), 0, 255),
        (int)std::clamp((int)std::round(g * 255.0f), 0, 255),
        (int)std::clamp((int)std::round(b * 255.0f), 0, 255),
        (int)std::clamp((int)std::round(a * 255.0f), 0, 255));
    return buf;
}

ColorRGBA ColorRGBA::FromRGBA(uint8_t R, uint8_t G, uint8_t B, uint8_t A)
{
    return { R / 255.0f, G / 255.0f, B / 255.0f, A / 255.0f };
}

ColorRGBA ColorRGBA::FromColorRef(COLORREF c, float alpha)
{
    return { GetRValue(c) / 255.0f, GetGValue(c) / 255.0f, GetBValue(c) / 255.0f, alpha };
}

ColorRGBA ColorRGBA::Lerp(const ColorRGBA& a, const ColorRGBA& b, float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        a.r + (b.r - a.r) * t,
        a.g + (b.g - a.g) * t,
        a.b + (b.b - a.b) * t,
        a.a + (b.a - a.a) * t
    };
}

ColorRGBA ColorRGBA::FromHex(const std::wstring& hex, ColorRGBA fallback)
{
    std::wstring s = hex;
    if (!s.empty() && s[0] == L'#')
    {
        s = s.substr(1);
    }
    if (s.size() != 6 && s.size() != 8)
    {
        return fallback;
    }
    unsigned int vals[4] = { 0, 0, 0, 255 };
    for (size_t i = 0; i < s.size() / 2; ++i)
    {
        unsigned int v = 0;
        swscanf_s(s.substr(i * 2, 2).c_str(), L"%x", &v);
        vals[i] = v;
    }
    return FromRGBA((uint8_t)vals[0], (uint8_t)vals[1], (uint8_t)vals[2], (uint8_t)vals[3]);
}

PieTheme::PieTheme()
{
    accentColor = ColorRGBA::FromRGBA(0, 120, 212, 255);
    surfaceColor = ColorRGBA::FromRGBA(32, 32, 36, 232);
    surfaceHoverColor = ColorRGBA::FromRGBA(48, 52, 60, 245);
    centerHubColor = ColorRGBA::FromRGBA(28, 28, 32, 242);
    borderColor = ColorRGBA::FromRGBA(255, 255, 255, 42);
    textColor = ColorRGBA::FromRGBA(248, 248, 252, 255);
    subtextColor = ColorRGBA::FromRGBA(180, 185, 198, 220);
    trailColor = ColorRGBA::FromRGBA(24, 24, 28, 210);
    wedgeColor = ColorRGBA::FromRGBA(255, 255, 255, 34);
    backdropColor = ColorRGBA::FromRGBA(10, 12, 18, 85);
}

namespace WinSystemInfo
{
    bool IsSystemLightTheme()
    {
        DWORD val = 0;
        DWORD sz = sizeof(val);
        if (RegGetValueW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &val, &sz) == ERROR_SUCCESS)
        {
            return val != 0;
        }
        return false;
    }

    ColorRGBA GetSystemAccentColor()
    {
        DWORD color = 0;
        DWORD sz = sizeof(color);
        if (RegGetValueW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\DWM",
            L"AccentColor", RRF_RT_REG_DWORD, nullptr, &color, &sz) == ERROR_SUCCESS)
        {
            uint8_t r = (uint8_t)((color >> 0) & 0xFF);
            uint8_t g = (uint8_t)((color >> 8) & 0xFF);
            uint8_t b = (uint8_t)((color >> 16) & 0xFF);
            return ColorRGBA::FromRGBA(r, g, b, 255);
        }
        return ColorRGBA::FromRGBA(0, 120, 212, 255);
    }

    static int CALLBACK EnumFontProc(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM lParam)
    {
        *reinterpret_cast<bool*>(lParam) = true;
        return 0;
    }

    static bool IsFontInstalled(const wchar_t* familyName)
    {
        bool found = false;
        HDC hdc = GetDC(nullptr);
        if (hdc)
        {
            LOGFONTW lf = {};
            lf.lfCharSet = DEFAULT_CHARSET;
            wcsncpy_s(lf.lfFaceName, familyName, LF_FACESIZE - 1);
            EnumFontFamiliesExW(hdc, &lf, EnumFontProc, reinterpret_cast<LPARAM>(&found), 0);
            ReleaseDC(nullptr, hdc);
        }
        return found;
    }

    const wchar_t* GetUiFontName()
    {
        static const wchar_t* cached = nullptr;
        if (!cached)
        {
            cached = IsFontInstalled(L"Segoe UI Variable Display") ? L"Segoe UI Variable Display" : L"Segoe UI";
        }
        return cached;
    }

    const wchar_t* GetIconFontName()
    {
        static const wchar_t* cached = nullptr;
        if (!cached)
        {
            cached = IsFontInstalled(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
        }
        return cached;
    }
}
