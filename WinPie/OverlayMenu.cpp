#include "OverlayMenu.h"
#include "ConfigManager.h"
#include "ThemeManager.h"
#include "D2DDevice.h"
#include "D2DDrawHelper.h"
#include "SettingsUI.h"
#include "shellapi.h"
#include "wrl/client.h"

using Microsoft::WRL::ComPtr;

OverlayMenu g_Overlay;

namespace
{
    constexpr float kTwoPi = 6.28318530718f;
    constexpr float kPi = 3.14159265359f;

    float NormalizeAngle(float a)
    {
        while (a < 0.0f)
        {
            a += kTwoPi;
        }
        while (a >= kTwoPi)
        {
            a -= kTwoPi;
        }
        return a;
    }

    float AngleDiff(float a, float b)
    {
        float d = NormalizeAngle(a - b);
        if (d > kPi)
        {
            d -= kTwoPi;
        }
        return d;
    }

    float EaseOutBack(float t)
    {
        t = std::clamp(t, 0.0f, 1.0f);
        const float c1 = 1.35f;
        const float c3 = c1 + 1.0f;
        float x = t - 1.0f;
        return 1.0f + c3 * x * x * x + c1 * x * x;
    }

    float EaseOutCubic(float t)
    {
        t = std::clamp(t, 0.0f, 1.0f);
        float x = 1.0f - t;
        return 1.0f - x * x * x;
    }

    float Dist2D(D2D1_POINT_2F a, D2D1_POINT_2F b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        return std::sqrt(dx * dx + dy * dy);
    }
}

OverlayMenu::OverlayMenu()
{
    QueryPerformanceFrequency(&m_qpcFreq);
    QueryPerformanceCounter(&m_lastTick);
}

bool OverlayMenu::Initialize(HWND hwnd)
{
    m_hwnd = hwnd;
    return g_D2D.Initialize(hwnd);
}

bool OverlayMenu::IsVisible() const
{
    return m_visible;
}

bool OverlayMenu::IsClosing() const
{
    return m_visible && !m_showing;
}

void OverlayMenu::OnThemeOrSettingsChanged()
{
    if (m_visible)
    {
        for (auto& lvl : m_stack)
        {
            lvl.items = g_Config.LoadItemsFromFolder(lvl.folderPath);
            if (lvl.items.empty())
            {
                lvl.items.push_back({ L"Empty", L"", false, { IconKind::FluentGlyph, L"", 0xE8B7 } });
            }
            lvl.itemHoverAnim.assign(lvl.items.size(), 0.0f);
            ComputeLevelAngles(lvl);
        }
        RenderFrame();
    }
}

D2D1_POINT_2F OverlayMenu::ClampCenterToScreen(D2D1_POINT_2F p, float margin) const
{
    p.x = std::clamp(p.x, margin, std::max(margin, (float)g_D2D.Width() - margin));
    p.y = std::clamp(p.y, margin, std::max(margin, (float)g_D2D.Height() - margin));
    return p;
}

void OverlayMenu::ComputeLevelAngles(MenuLevel& lvl) const
{
    size_t n = lvl.items.size();
    lvl.itemAngles.resize(n);
    if (n == 0)
    {
        return;
    }

    if (g_Config.Settings().mode == MenuMode::NodeChain && lvl.hasParent)
    {
        float totalSlots = (float)(n + 1);
        float step = kTwoPi / totalSlots;
        for (size_t i = 0; i < n; ++i)
        {
            lvl.itemAngles[i] = NormalizeAngle(lvl.parentAngle + step * (float)(i + 1));
        }
    }
    else
    {
        float step = kTwoPi / (float)n;
        float start = -kPi * 0.5f;
        for (size_t i = 0; i < n; ++i)
        {
            lvl.itemAngles[i] = NormalizeAngle(start + step * (float)i);
        }
    }
}

void OverlayMenu::PushLevel(const std::wstring& title, const std::wstring& folderPath,
    const IconRef& hubIcon, D2D1_POINT_2F desiredCenter, bool hasParent, float parentAngle)
{
    PieTheme theme = g_Themes.GetResolvedActiveTheme();
    float scale = g_Config.Settings().menuScale;
    float margin = (theme.ringRadius + theme.nodeRadius + 28.0f) * scale;

    MenuLevel lvl;
    lvl.title = title;
    lvl.folderPath = folderPath;
    lvl.hubIcon = hubIcon;
    lvl.center = ClampCenterToScreen(desiredCenter, margin);
    lvl.hasParent = hasParent;
    lvl.parentAngle = parentAngle;
    lvl.openAnim = 0.0f;
    lvl.items = g_Config.LoadItemsFromFolder(folderPath);
    if (lvl.items.empty())
    {
        lvl.items.push_back({ L"(Empty Folder)", L"", false, { IconKind::FluentGlyph, L"", 0xE8B7 } });
    }
    lvl.itemHoverAnim.assign(lvl.items.size(), 0.0f);

    if (hasParent && !m_stack.empty())
    {
        D2D1_POINT_2F prev = m_stack.back().center;
        float dist = Dist2D(prev, lvl.center);
        float minTrail = (theme.ringRadius * 1.15f) * scale;
        if (dist < minTrail && dist > 1.0f)
        {
            float dx = (lvl.center.x - prev.x) / dist;
            float dy = (lvl.center.y - prev.y) / dist;
            lvl.center = ClampCenterToScreen({ prev.x + dx * minTrail, prev.y + dy * minTrail }, margin);
        }
        lvl.parentAngle = NormalizeAngle(std::atan2(prev.y - lvl.center.y, prev.x - lvl.center.x));
    }

    ComputeLevelAngles(lvl);
    m_stack.push_back(std::move(lvl));
    m_wedgeAlphaAnim = 0.0f;
}

void OverlayMenu::PopLevel()
{
    if (m_stack.size() > 1)
    {
        m_stack.pop_back();
        m_stack.back().selectedChildIndex = -1;
        m_stack.back().hoverIndex = -1;
        m_wedgeAlphaAnim = 0.0f;
    }
    else
    {
        Hide();
    }
}

void OverlayMenu::Show()
{
    POINT cursor = {};
    GetCursorPos(&cursor);
    HMONITOR mon = MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(mon, &mi);
    m_monitorRect = mi.rcMonitor;

    int w = m_monitorRect.right - m_monitorRect.left;
    int h = m_monitorRect.bottom - m_monitorRect.top;

    SetWindowPos(m_hwnd, HWND_TOPMOST, m_monitorRect.left, m_monitorRect.top, w, h, SWP_SHOWWINDOW);
    g_D2D.EnsureSwapChain(w, h);

    D2D1_POINT_2F startCenter = {};
    if (g_Config.Settings().openPosition == OpenPosition::AtCursor)
    {
        startCenter = { (float)(cursor.x - m_monitorRect.left), (float)(cursor.y - m_monitorRect.top) };
    }
    else
    {
        startCenter = { w * 0.5f, h * 0.5f };
    }

    m_mousePos = { (float)(cursor.x - m_monitorRect.left), (float)(cursor.y - m_monitorRect.top) };
    m_stack.clear();
    IconRef rootIcon = { IconKind::FluentGlyph, L"", 0xE71D };
    PushLevel(L"WinPie", g_Config.Settings().rootFolder, rootIcon, startCenter, false, 0.0f);

    m_visible = true;
    m_showing = true;
    m_masterAnim = 0.0f;
    m_wedgeAlphaAnim = 0.0f;
    m_hoverBreadcrumb = -1;
    m_settingsPillHover = false;
    QueryPerformanceCounter(&m_lastTick);

    SetForegroundWindow(m_hwnd);
    SetFocus(m_hwnd);
    RenderFrame();
}

void OverlayMenu::Hide()
{
    m_showing = false;
}

void OverlayMenu::Toggle()
{
    if (!m_visible || !m_showing)
    {
        Show();
    }
    else
    {
        Hide();
    }
}

void OverlayMenu::TickAndRender()
{
    if (!m_visible)
    {
        return;
    }

    LARGE_INTEGER now = {};
    QueryPerformanceCounter(&now);
    float dt = (float)(now.QuadPart - m_lastTick.QuadPart) / (float)m_qpcFreq.QuadPart;
    m_lastTick = now;
    dt = std::clamp(dt, 0.001f, 0.05f);

    float spd = g_Config.Settings().animSpeed;

    if (m_showing)
    {
        m_masterAnim = std::min(1.0f, m_masterAnim + dt * 6.5f * spd);
    }
    else
    {
        m_masterAnim = std::max(0.0f, m_masterAnim - dt * 9.0f * spd);
        if (m_masterAnim <= 0.005f)
        {
            m_visible = false;
            ShowWindow(m_hwnd, SW_HIDE);
            return;
        }
    }

    float damp = 1.0f - std::exp(-16.0f * spd * dt);
    for (auto& lvl : m_stack)
    {
        lvl.openAnim = std::min(1.0f, lvl.openAnim + dt * 6.0f * spd);
        for (size_t i = 0; i < lvl.itemHoverAnim.size(); ++i)
        {
            float target = ((int)i == lvl.hoverIndex) ? 1.0f : 0.0f;
            lvl.itemHoverAnim[i] += (target - lvl.itemHoverAnim[i]) * damp;
        }
    }

    if (!m_stack.empty())
    {
        const auto& active = m_stack.back();
        if (active.hoverIndex >= 0 && active.hoverIndex < (int)active.itemAngles.size())
        {
            float targetAng = active.itemAngles[active.hoverIndex];
            if (m_wedgeAlphaAnim < 0.05f)
            {
                m_wedgeAngleAnim = targetAng;
            }
            else
            {
                m_wedgeAngleAnim = NormalizeAngle(m_wedgeAngleAnim + AngleDiff(targetAng, m_wedgeAngleAnim) * damp);
            }
            m_wedgeAlphaAnim += (1.0f - m_wedgeAlphaAnim) * damp;
        }
        else
        {
            m_wedgeAlphaAnim += (0.0f - m_wedgeAlphaAnim) * damp;
        }
    }

    RenderFrame();
}

int OverlayMenu::HitTestBreadcrumb(D2D1_POINT_2F pt, float scale) const
{
    if (g_Config.Settings().mode != MenuMode::NodeChain || m_stack.size() <= 1)
    {
        return -1;
    }
    float r = 28.0f * scale;
    for (size_t i = 0; i + 1 < m_stack.size(); ++i)
    {
        if (Dist2D(pt, m_stack[i].center) <= r)
        {
            return (int)i;
        }
    }
    return -1;
}

bool OverlayMenu::HitTestCenterHub(D2D1_POINT_2F pt, const PieTheme& theme, float scale) const
{
    if (m_stack.empty())
    {
        return false;
    }
    return Dist2D(pt, m_stack.back().center) <= theme.hubRadius * scale;
}

bool OverlayMenu::HitTestSettingsPill(D2D1_POINT_2F pt) const
{
    float x = (float)g_D2D.Width() - 134.0f;
    float y = 22.0f;
    return pt.x >= x && pt.x <= x + 112.0f && pt.y >= y && pt.y <= y + 36.0f;
}

int OverlayMenu::HitTestActiveLevel(D2D1_POINT_2F pt, const PieTheme& theme, float scale) const
{
    if (m_stack.empty())
    {
        return -1;
    }
    const auto& lvl = m_stack.back();
    if (lvl.items.empty())
    {
        return -1;
    }

    float d = Dist2D(pt, lvl.center);
    if (g_Config.Settings().mode == MenuMode::NodeChain)
    {
        float ringR = theme.ringRadius * scale;
        float nodeR = (theme.nodeRadius + 4.0f) * scale;
        for (size_t i = 0; i < lvl.items.size(); ++i)
        {
            D2D1_POINT_2F np = {
                lvl.center.x + std::cos(lvl.itemAngles[i]) * ringR,
                lvl.center.y + std::sin(lvl.itemAngles[i]) * ringR
            };
            if (Dist2D(pt, np) <= nodeR)
            {
                return (int)i;
            }
        }
        return -1;
    }
    else
    {
        float rInner = (theme.hubRadius + 10.0f) * scale;
        float rOuter = (theme.ringRadius + 78.0f) * scale;
        if (d < rInner || d > rOuter)
        {
            return -1;
        }
        float ang = NormalizeAngle(std::atan2(pt.y - lvl.center.y, pt.x - lvl.center.x));
        int best = -1;
        float bestDiff = 999.0f;
        for (size_t i = 0; i < lvl.itemAngles.size(); ++i)
        {
            float diff = std::fabs(AngleDiff(ang, lvl.itemAngles[i]));
            if (diff < bestDiff)
            {
                bestDiff = diff;
                best = (int)i;
            }
        }
        return best;
    }
}

void OverlayMenu::OnMouseMove(POINT clientPt)
{
    if (!m_visible || !m_showing)
    {
        return;
    }
    m_mousePos = { (float)clientPt.x, (float)clientPt.y };

    PieTheme theme = g_Themes.GetResolvedActiveTheme();
    float scale = g_Config.Settings().menuScale;

    m_settingsPillHover = HitTestSettingsPill(m_mousePos);
    if (m_settingsPillHover)
    {
        m_hoverBreadcrumb = -1;
        if (!m_stack.empty())
        {
            m_stack.back().hoverIndex = -1;
        }
        return;
    }

    m_hoverBreadcrumb = HitTestBreadcrumb(m_mousePos, scale);
    if (m_hoverBreadcrumb >= 0)
    {
        if (!m_stack.empty())
        {
            m_stack.back().hoverIndex = -1;
        }
        return;
    }

    if (!m_stack.empty())
    {
        m_stack.back().hoverIndex = HitTestActiveLevel(m_mousePos, theme, scale);
    }
}

void OverlayMenu::OnLeftClick(POINT clientPt)
{
    if (!m_visible || !m_showing)
    {
        return;
    }
    D2D1_POINT_2F pt = { (float)clientPt.x, (float)clientPt.y };

    if (HitTestSettingsPill(pt))
    {
        Hide();
        g_Settings.Open();
        return;
    }

    PieTheme theme = g_Themes.GetResolvedActiveTheme();
    float scale = g_Config.Settings().menuScale;

    int bc = HitTestBreadcrumb(pt, scale);
    if (bc >= 0 && bc < (int)m_stack.size() - 1)
    {
        m_stack.resize((size_t)bc + 1);
        m_stack.back().selectedChildIndex = -1;
        m_stack.back().hoverIndex = -1;
        return;
    }

    if (HitTestCenterHub(pt, theme, scale))
    {
        PopLevel();
        return;
    }

    if (m_stack.empty())
    {
        return;
    }
    int idx = HitTestActiveLevel(pt, theme, scale);
    if (idx >= 0 && idx < (int)m_stack.back().items.size())
    {
        const PieItem item = m_stack.back().items[idx];
        if (item.isCategory)
        {
            m_stack.back().selectedChildIndex = idx;
            float ang = m_stack.back().itemAngles[idx];
            if (g_Config.Settings().mode == MenuMode::NodeChain)
            {
                float dist = (theme.ringRadius * 1.45f) * scale;
                D2D1_POINT_2F nextCenter = {
                    m_stack.back().center.x + std::cos(ang) * dist,
                    m_stack.back().center.y + std::sin(ang) * dist
                };
                PushLevel(item.label, item.path, item.icon, nextCenter, true, NormalizeAngle(ang + kPi));
            }
            else
            {
                PushLevel(item.label, item.path, item.icon, m_stack.back().center, true, 0.0f);
            }
        }
        else if (!item.path.empty())
        {
            LaunchItem(item.path);
            Hide();
        }
        else
        {
            Hide();
        }
    }
    else if (g_Config.Settings().closeOnClickOutside)
    {
        Hide();
    }
}

void OverlayMenu::OnRightClick(POINT)
{
    if (!m_visible || !m_showing)
    {
        return;
    }
    PopLevel();
}

void OverlayMenu::OnKeyDown(WPARAM vk)
{
    if (!m_visible || !m_showing)
    {
        return;
    }
    if (vk == VK_ESCAPE)
    {
        Hide();
    }
    else if (vk == VK_BACK)
    {
        PopLevel();
    }
}

void OverlayMenu::LaunchItem(const std::wstring& path)
{
    ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void OverlayMenu::RenderFrame()
{
    if (!g_D2D.BeginFrame())
    {
        return;
    }

    PieTheme theme = g_Themes.GetResolvedActiveTheme();
    float opa = EaseOutCubic(m_masterAnim);
    float scale = g_Config.Settings().menuScale;

    float dimAlpha = g_Config.Settings().backdropOpacity * opa;
    if (dimAlpha > 0.002f)
    {
        ComPtr<ID2D1SolidColorBrush> bgBrush;
        ColorRGBA bg = theme.backdropColor;
        bg.a = dimAlpha;
        g_D2D.Context()->CreateSolidColorBrush(bg.ToD2D(), &bgBrush);
        g_D2D.Context()->FillRectangle(
            D2D1::RectF(0, 0, (float)g_D2D.Width(), (float)g_D2D.Height()), bgBrush.Get());
    }

    if (g_Config.Settings().mode == MenuMode::NodeChain)
    {
        RenderNodeChainMode(theme, opa, scale);
    }
    else
    {
        RenderRadialPieMode(theme, opa, scale);
    }

    RenderSettingsPill(theme, opa);
    g_D2D.EndFrameAndPresent();
}

void OverlayMenu::RenderNodeChainMode(const PieTheme& theme, float masterOpa, float scale)
{
    if (m_stack.empty())
    {
        return;
    }
    auto* rt = g_D2D.Context();
    auto* fac = g_D2D.Factory();
    auto* dw = g_D2D.DWrite();
    const auto& active = m_stack.back();

    if (m_stack.size() > 1)
    {
        ComPtr<ID2D1StrokeStyle> strokeStyle;
        D2D1_STROKE_STYLE_PROPERTIES sp = D2D1::StrokeStyleProperties(
            D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND);
        fac->CreateStrokeStyle(sp, nullptr, 0, &strokeStyle);

        for (size_t i = 0; i + 1 < m_stack.size(); ++i)
        {
            D2D1_POINT_2F pA = m_stack[i].center;
            D2D1_POINT_2F pB = m_stack[i + 1].center;
            float anim = EaseOutCubic(m_stack[i + 1].openAnim);
            D2D1_POINT_2F pCur = {
                pA.x + (pB.x - pA.x) * anim,
                pA.y + (pB.y - pA.y) * anim
            };

            ComPtr<ID2D1SolidColorBrush> shBrush;
            rt->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.25f * masterOpa), &shBrush);
            rt->DrawLine({ pA.x, pA.y + 3.0f }, { pCur.x, pCur.y + 3.0f },
                shBrush.Get(), (theme.trailWidth + 3.0f) * scale, strokeStyle.Get());

            ComPtr<ID2D1SolidColorBrush> trailBrush;
            rt->CreateSolidColorBrush(theme.trailColor.ToD2D(masterOpa), &trailBrush);
            rt->DrawLine(pA, pCur, trailBrush.Get(), theme.trailWidth * scale, strokeStyle.Get());

            ComPtr<ID2D1SolidColorBrush> sheenBrush;
            rt->CreateSolidColorBrush(theme.accentColor.ToD2D(masterOpa * 0.35f), &sheenBrush);
            rt->DrawLine(pA, pCur, sheenBrush.Get(), std::max(1.5f, theme.trailWidth * 0.35f * scale), strokeStyle.Get());
        }
    }

    for (size_t i = 0; i + 1 < m_stack.size(); ++i)
    {
        const auto& parent = m_stack[i];
        bool hovered = ((int)i == m_hoverBreadcrumb);
        float r = (hovered ? 29.0f : 25.0f) * scale;

        D2DDraw::SoftShadowCircle(rt, parent.center, r, masterOpa);

        ComPtr<ID2D1SolidColorBrush> outerRingBrush;
        ColorRGBA ringCol = hovered ? theme.accentColor : theme.borderColor;
        rt->CreateSolidColorBrush(ringCol.ToD2D(masterOpa * (hovered ? 0.85f : 0.55f)), &outerRingBrush);
        rt->DrawEllipse(D2D1::Ellipse(parent.center, r + 4.5f * scale, r + 4.5f * scale),
            outerRingBrush.Get(), hovered ? 1.8f : 1.1f);

        ColorRGBA fill = hovered ? theme.surfaceHoverColor : theme.centerHubColor;
        ColorRGBA border = hovered ? theme.accentColor : theme.borderColor;
        D2DDraw::GlassCircle(rt, parent.center, r, fill, border, hovered ? 2.0f : theme.borderWidth, masterOpa);

        PieItem dummy = { parent.title, parent.folderPath, true, parent.hubIcon };
        D2DDraw::ItemIcon(rt, dw, dummy, parent.center, r * 1.05f, theme.textColor, masterOpa);
    }

    float openT = EaseOutBack(active.openAnim);
    float ringR = theme.ringRadius * scale * (0.45f + 0.55f * openT);
    float baseNodeR = theme.nodeRadius * scale;

    for (size_t i = 0; i < active.items.size(); ++i)
    {
        const auto& item = active.items[i];
        float hAnim = active.itemHoverAnim[i];
        float ang = active.itemAngles[i];
        float itemRingR = ringR + hAnim * 7.0f * scale;
        float nodeR = baseNodeR * (0.72f + 0.28f * std::min(1.1f, openT)) * (1.0f + 0.16f * hAnim);

        D2D1_POINT_2F pos = {
            active.center.x + std::cos(ang) * itemRingR,
            active.center.y + std::sin(ang) * itemRingR
        };

        if (hAnim > 0.02f && theme.glowIntensity > 0.01f)
        {
            D2D1_GRADIENT_STOP gStops[2] = {
                { 0.45f, theme.accentColor.ToD2D(0.45f * hAnim * theme.glowIntensity * masterOpa) },
                { 1.00f, theme.accentColor.ToD2D(0.0f) }
            };
            ComPtr<ID2D1GradientStopCollection> gCol;
            rt->CreateGradientStopCollection(gStops, 2, &gCol);
            ComPtr<ID2D1RadialGradientBrush> gBrush;
            float gr = nodeR * 1.65f;
            rt->CreateRadialGradientBrush(
                D2D1::RadialGradientBrushProperties(pos, { 0, 0 }, gr, gr), gCol.Get(), &gBrush);
            rt->FillEllipse(D2D1::Ellipse(pos, gr, gr), gBrush.Get());
        }

        D2DDraw::SoftShadowCircle(rt, pos, nodeR, masterOpa);

        ColorRGBA fill = ColorRGBA::Lerp(theme.surfaceColor, theme.surfaceHoverColor, hAnim);
        if (hAnim > 0.01f)
        {
            fill = ColorRGBA::Lerp(fill, theme.accentColor, hAnim * 0.22f);
        }

        ColorRGBA border = ColorRGBA::Lerp(theme.borderColor, theme.accentColor, hAnim);
        float bw = theme.borderWidth + hAnim * 1.2f;
        D2DDraw::GlassCircle(rt, pos, nodeR, fill, border, bw, masterOpa);

        ColorRGBA iconTint = ColorRGBA::Lerp(theme.textColor, theme.accentColor, hAnim * 0.25f);
        D2DDraw::ItemIcon(rt, dw, item, pos, nodeR * 1.15f, iconTint, masterOpa);

        if (item.isCategory)
        {
            D2D1_POINT_2F dotP = {
                pos.x + std::cos(ang) * (nodeR + 6.0f * scale),
                pos.y + std::sin(ang) * (nodeR + 6.0f * scale)
            };
            ComPtr<ID2D1SolidColorBrush> catDot;
            ColorRGBA dotCol = ColorRGBA::Lerp(theme.subtextColor, theme.accentColor, hAnim);
            rt->CreateSolidColorBrush(dotCol.ToD2D(masterOpa * 0.9f), &catDot);
            rt->FillEllipse(D2D1::Ellipse(dotP, 3.0f * scale, 3.0f * scale), catDot.Get());
        }

        if (g_Config.Settings().showLabelsOnNodes)
        {
            ComPtr<ID2D1SolidColorBrush> lblBrush;
            rt->CreateSolidColorBrush(theme.textColor.ToD2D(masterOpa * 0.92f), &lblBrush);
            D2D1_RECT_F tr = D2D1::RectF(pos.x - 56.0f * scale, pos.y + nodeR + 5.0f * scale,
                pos.x + 56.0f * scale, pos.y + nodeR + 24.0f * scale);
            rt->DrawTextW(item.label.c_str(), (UINT32)item.label.size(), g_D2D.FontSubtitle(), tr, lblBrush.Get());
        }
    }

    float hubR = theme.hubRadius * scale * (0.78f + 0.22f * std::min(1.08f, openT));
    D2DDraw::SoftShadowCircle(rt, active.center, hubR, masterOpa);

    bool hasHover = (active.hoverIndex >= 0 && active.hoverIndex < (int)active.items.size());
    ColorRGBA hubBorder = hasHover
        ? ColorRGBA::Lerp(theme.borderColor, theme.accentColor, 0.55f)
        : theme.borderColor;
    D2DDraw::GlassCircle(rt, active.center, hubR, theme.centerHubColor, hubBorder, theme.borderWidth + 0.3f, masterOpa);

    std::wstring mainText = hasHover ? active.items[active.hoverIndex].label : active.title;
    std::wstring subText;
    if (hasHover)
    {
        subText = active.items[active.hoverIndex].isCategory ? L"Submenu" : L"Open";
    }
    else if (m_stack.size() > 1)
    {
        subText = L"Back";
    }

    ComPtr<ID2D1SolidColorBrush> textBrush;
    ComPtr<ID2D1SolidColorBrush> subBrush;
    rt->CreateSolidColorBrush(theme.textColor.ToD2D(masterOpa), &textBrush);
    rt->CreateSolidColorBrush(theme.subtextColor.ToD2D(masterOpa * 0.85f), &subBrush);

    float pad = hubR * 0.86f;
    if (subText.empty())
    {
        D2D1_RECT_F rc = D2D1::RectF(active.center.x - pad, active.center.y - pad,
            active.center.x + pad, active.center.y + pad);
        rt->DrawTextW(mainText.c_str(), (UINT32)mainText.size(), g_D2D.FontTitle(), rc, textBrush.Get());
    }
    else
    {
        D2D1_RECT_F rcTop = D2D1::RectF(active.center.x - pad, active.center.y - hubR * 0.45f,
            active.center.x + pad, active.center.y + hubR * 0.14f);
        D2D1_RECT_F rcBot = D2D1::RectF(active.center.x - pad, active.center.y + hubR * 0.12f,
            active.center.x + pad, active.center.y + hubR * 0.55f);
        rt->DrawTextW(mainText.c_str(), (UINT32)mainText.size(), g_D2D.FontTitle(), rcTop, textBrush.Get());
        rt->DrawTextW(subText.c_str(), (UINT32)subText.size(), g_D2D.FontSubtitle(), rcBot, subBrush.Get());
    }
}

void OverlayMenu::RenderRadialPieMode(const PieTheme& theme, float masterOpa, float scale)
{
    if (m_stack.empty())
    {
        return;
    }
    auto* rt = g_D2D.Context();
    auto* fac = g_D2D.Factory();
    auto* dw = g_D2D.DWrite();
    const auto& active = m_stack.back();
    size_t n = active.items.size();
    if (n == 0)
    {
        return;
    }

    float openT = EaseOutBack(active.openAnim);
    float rInnerBase = (theme.hubRadius + 10.0f) * scale * (0.65f + 0.35f * openT);
    float rOuterBase = (theme.ringRadius + 74.0f) * scale * (0.65f + 0.35f * openT);
    float sliceStep = kTwoPi / (float)n;
    float gap = (n > 1) ? 0.032f : 0.0f;

    D2DDraw::SoftShadowCircle(rt, active.center, rOuterBase * 0.96f, masterOpa * 0.7f);

    for (size_t i = 0; i < n; ++i)
    {
        const auto& item = active.items[i];
        float hAnim = active.itemHoverAnim[i];
        float midAng = active.itemAngles[i];
        float startAng = midAng - sliceStep * 0.5f + gap * 0.5f;
        float sweep = sliceStep - gap;

        float rIn = rInnerBase + hAnim * 4.0f * scale;
        float rOut = rOuterBase + hAnim * 12.0f * scale;

        ColorRGBA topFill = ColorRGBA::Lerp(theme.surfaceColor, theme.accentColor, hAnim * 0.55f);
        ColorRGBA botFill = ColorRGBA::Lerp(theme.surfaceColor, theme.surfaceHoverColor, hAnim);
        ColorRGBA border = ColorRGBA::Lerp(theme.borderColor, theme.accentColor, hAnim);

        D2DDraw::SliceArc(rt, fac, active.center, rIn, rOut, startAng, sweep,
            topFill, botFill, border, theme.borderWidth + hAnim * 1.0f, masterOpa);

        float contentR = (rIn + rOut) * 0.5f;
        D2D1_POINT_2F iconPos = {
            active.center.x + std::cos(midAng) * contentR,
            active.center.y + std::sin(midAng) * contentR - 10.0f * scale
        };
        D2DDraw::ItemIcon(rt, dw, item, iconPos, (30.0f + hAnim * 4.0f) * scale, theme.textColor, masterOpa);

        ComPtr<ID2D1SolidColorBrush> lblBrush;
        rt->CreateSolidColorBrush(theme.textColor.ToD2D(masterOpa), &lblBrush);
        D2D1_RECT_F tr = D2D1::RectF(
            iconPos.x - 52.0f * scale, iconPos.y + 16.0f * scale,
            iconPos.x + 52.0f * scale, iconPos.y + 38.0f * scale);
        rt->DrawTextW(item.label.c_str(), (UINT32)item.label.size(), g_D2D.FontLabel(), tr, lblBrush.Get());
    }

    float hubR = theme.hubRadius * scale * (0.75f + 0.25f * std::min(1.06f, openT));
    D2DDraw::SoftShadowCircle(rt, active.center, hubR, masterOpa);
    D2DDraw::GlassCircle(rt, active.center, hubR, theme.centerHubColor, theme.borderColor, theme.borderWidth, masterOpa);

    bool hasHover = (active.hoverIndex >= 0 && active.hoverIndex < (int)n);
    std::wstring mainText = hasHover ? active.items[active.hoverIndex].label : active.title;
    std::wstring subText = (m_stack.size() > 1 && !hasHover) ? L"Back" : L"";

    ComPtr<ID2D1SolidColorBrush> textBrush;
    ComPtr<ID2D1SolidColorBrush> subBrush;
    rt->CreateSolidColorBrush(theme.textColor.ToD2D(masterOpa), &textBrush);
    rt->CreateSolidColorBrush(theme.subtextColor.ToD2D(masterOpa), &subBrush);
    float pad = hubR * 0.85f;
    D2D1_RECT_F rc = D2D1::RectF(active.center.x - pad, active.center.y - pad,
        active.center.x + pad, active.center.y + pad);
    rt->DrawTextW(mainText.c_str(), (UINT32)mainText.size(), g_D2D.FontTitle(), rc, textBrush.Get());
    if (!subText.empty())
    {
        D2D1_RECT_F rcSub = D2D1::RectF(active.center.x - pad, active.center.y + hubR * 0.22f,
            active.center.x + pad, active.center.y + hubR * 0.60f);
        rt->DrawTextW(subText.c_str(), (UINT32)subText.size(), g_D2D.FontSubtitle(), rcSub, subBrush.Get());
    }
}

void OverlayMenu::RenderSettingsPill(const PieTheme& theme, float masterOpa)
{
    auto* rt = g_D2D.Context();
    auto* dw = g_D2D.DWrite();
    float w = (float)g_D2D.Width();

    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(
        D2D1::RectF(w - 134.0f, 22.0f, w - 22.0f, 58.0f), 18.0f, 18.0f);

    ColorRGBA fill = m_settingsPillHover ? theme.surfaceHoverColor : theme.surfaceColor;
    ColorRGBA border = m_settingsPillHover ? theme.accentColor : theme.borderColor;

    ComPtr<ID2D1SolidColorBrush> fBrush;
    ComPtr<ID2D1SolidColorBrush> bBrush;
    ComPtr<ID2D1SolidColorBrush> tBrush;
    rt->CreateSolidColorBrush(fill.ToD2D(masterOpa * 0.92f), &fBrush);
    rt->CreateSolidColorBrush(border.ToD2D(masterOpa), &bBrush);
    rt->CreateSolidColorBrush(theme.textColor.ToD2D(masterOpa), &tBrush);

    rt->FillRoundedRectangle(rr, fBrush.Get());
    rt->DrawRoundedRectangle(rr, bBrush.Get(), 1.2f);

    D2DDraw::FluentGlyph(rt, dw, 0xE713, { w - 112.0f, 40.0f }, 15.0f, theme.textColor, masterOpa);

    D2D1_RECT_F tr = D2D1::RectF(w - 98.0f, 22.0f, w - 26.0f, 58.0f);
    rt->DrawTextW(L"Settings", 8, g_D2D.FontLabel(), tr, tBrush.Get());
}
