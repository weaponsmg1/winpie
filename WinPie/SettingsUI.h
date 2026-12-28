#pragma once

#include "Types.h"
#include "SettingsControls.h"
#include "d2d1.h"
#include "dwrite.h"
#include "wrl/client.h"
#include "vector"

using Microsoft::WRL::ComPtr;

enum class SettingsTab : int
{
    General = 0,
    Themes = 1,
    ThemeStudio = 2,
    MenuIcons = 3
};

class SettingsUI
{
public:
    SettingsUI();
    ~SettingsUI();

    void Initialize(HINSTANCE hInst);
    void Open();
    void Close();
    void OnSystemThemeChanged();
    bool IsOpen() const;

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void ApplyWindows11Style();
    bool EnsureRenderTarget();
    void DiscardRenderTarget();
    void Render();

    void RenderSidebar(const FluentPalette& pal);
    void RenderGeneralTab(const FluentPalette& pal, float x, float y, float w);
    void RenderThemesTab(const FluentPalette& pal, float x, float y, float w);
    void RenderStudioTab(const FluentPalette& pal, float x, float y, float w);
    void RenderStudioPreview(const FluentPalette& pal, const PieTheme& resolved, D2D1_RECT_F rc);
    void RenderMenuIconsTab(const FluentPalette& pal, float x, float y, float w);

    void DrawRowHeader(const FluentPalette& pal, D2D1_RECT_F cardRc, const std::wstring& title, const std::wstring& desc);
    void DrawTextLeft(const std::wstring& text, D2D1_RECT_F rc, IDWriteTextFormat* fmt, const ColorRGBA& col);
    void AddHit(D2D1_RECT_F rc, std::function<void()> fn);
    void AddSlider(D2D1_RECT_F trackRc, float minV, float maxV, std::function<void(float)> fn);

    PieTheme EnsureEditableCustomTheme();
    void RefreshMenuBrowser();
    void CreateNewCategoryFolder();
    void AddAppShortcutToCurrentFolder();
    void DeleteSelectedMenuItem();
    void ApplyThemeNameEdit();
    void DeleteSelectionInThemeName();
    int HitTestThemeNameChar(float clientX);
    void CopySelectionToClipboard();
    void PasteFromClipboard();

    HINSTANCE m_hInst = nullptr;
    HWND m_hwnd = nullptr;
    bool m_classRegistered = false;

    ComPtr<ID2D1Factory> m_d2dFactory;
    ComPtr<ID2D1HwndRenderTarget> m_rt;
    ComPtr<IDWriteFactory> m_dwFactory;
    ComPtr<IDWriteTextFormat> m_fontH1;
    ComPtr<IDWriteTextFormat> m_fontH2;
    ComPtr<IDWriteTextFormat> m_fontBody;
    ComPtr<IDWriteTextFormat> m_fontSmall;

    SettingsTab m_tab = SettingsTab::General;
    int m_iconPickerTab = 0;
    float m_scrollY = 0.0f;
    float m_maxScrollY = 0.0f;
    D2D1_POINT_2F m_mouse = { -1000.0f, -1000.0f };

    std::vector<UiHitBox> m_hits;
    std::vector<UiSliderBox> m_sliders;
    int m_draggingSlider = -1;
    bool m_bindingHotkey = false;
    bool m_micaEnabled = false;
    bool m_previewRadialMode = false;
    bool m_editingThemeName = false;
    bool m_draggingThemeText = false;
    std::wstring m_themeNameBuffer;
    int m_caretPos = 0;
    int m_selAnchor = 0;
    D2D1_RECT_F m_themeInputRect = {};

    std::wstring m_browseFolder;
    std::vector<PieItem> m_browseItems;
    int m_selectedItemIdx = -1;
};

extern SettingsUI g_Settings;
