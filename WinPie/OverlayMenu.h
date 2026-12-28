#pragma once

#include "Types.h"
#include "vector"

struct MenuLevel
{
    D2D1_POINT_2F center = { 0, 0 };
    std::wstring title;
    std::wstring folderPath;
    IconRef hubIcon;
    std::vector<PieItem> items;
    std::vector<float> itemAngles;
    std::vector<float> itemHoverAnim;
    int hoverIndex = -1;
    int selectedChildIndex = -1;
    float openAnim = 0.0f;
    bool hasParent = false;
    float parentAngle = 0.0f;
};

class OverlayMenu
{
public:
    OverlayMenu();

    bool Initialize(HWND hwnd);
    void OnThemeOrSettingsChanged();

    void Show();
    void Hide();
    void Toggle();
    bool IsVisible() const;
    bool IsClosing() const;

    void TickAndRender();
    void OnMouseMove(POINT clientPt);
    void OnLeftClick(POINT clientPt);
    void OnRightClick(POINT clientPt);
    void OnKeyDown(WPARAM vk);

private:
    void RenderFrame();
    void RenderNodeChainMode(const PieTheme& theme, float masterOpa, float scale);
    void RenderRadialPieMode(const PieTheme& theme, float masterOpa, float scale);
    void RenderSettingsPill(const PieTheme& theme, float masterOpa);

    void PushLevel(const std::wstring& title, const std::wstring& folderPath, const IconRef& hubIcon,
        D2D1_POINT_2F desiredCenter, bool hasParent, float parentAngle);
    void PopLevel();
    void ComputeLevelAngles(MenuLevel& lvl) const;

    int HitTestActiveLevel(D2D1_POINT_2F pt, const PieTheme& theme, float scale) const;
    int HitTestBreadcrumb(D2D1_POINT_2F pt, float scale) const;
    bool HitTestCenterHub(D2D1_POINT_2F pt, const PieTheme& theme, float scale) const;
    bool HitTestSettingsPill(D2D1_POINT_2F pt) const;

    void LaunchItem(const std::wstring& path);
    D2D1_POINT_2F ClampCenterToScreen(D2D1_POINT_2F p, float margin) const;

    HWND m_hwnd = nullptr;
    RECT m_monitorRect = {};

    bool m_visible = false;
    bool m_showing = false;
    float m_masterAnim = 0.0f;
    float m_wedgeAngleAnim = 0.0f;
    float m_wedgeAlphaAnim = 0.0f;
    bool m_settingsPillHover = false;
    int m_hoverBreadcrumb = -1;
    D2D1_POINT_2F m_mousePos = { 0, 0 };

    std::vector<MenuLevel> m_stack;
    LARGE_INTEGER m_qpcFreq = {};
    LARGE_INTEGER m_lastTick = {};
};

extern OverlayMenu g_Overlay;
