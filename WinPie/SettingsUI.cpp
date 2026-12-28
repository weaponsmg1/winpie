#include "SettingsUI.h"
#include "ConfigManager.h"
#include "ThemeManager.h"
#include "IconManager.h"
#include "D2DDrawHelper.h"
#include "OverlayMenu.h"
#include "TrayManager.h"
#include "WinPieApp.h"
#include "dwmapi.h"
#include "windowsx.h"
#include "shellapi.h"
#include "shlobj.h"

SettingsUI g_Settings;

namespace
{
    constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
    constexpr DWORD kDwmwaWindowCornerPreference = 33;
    constexpr DWORD kDwmwaSystemBackdropType = 38;
    constexpr DWORD kDwmsbtMainWindow = 2;
    constexpr DWORD kDwmwcpRound = 2;
}

SettingsUI::SettingsUI()
{
}

SettingsUI::~SettingsUI()
{
    DiscardRenderTarget();
}

void SettingsUI::Initialize(HINSTANCE hInst)
{
    m_hInst = hInst;
    D2D1_FACTORY_OPTIONS opts = {};
    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), &opts, &m_d2dFactory);
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &m_dwFactory);

    const wchar_t* uiFont = WinSystemInfo::GetUiFontName();
    m_dwFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 24.0f, L"en-us", &m_fontH1);
    m_dwFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 15.0f, L"en-us", &m_fontH2);
    m_dwFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_REGULAR,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13.5f, L"en-us", &m_fontBody);
    m_dwFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_REGULAR,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 11.5f, L"en-us", &m_fontSmall);
}

bool SettingsUI::IsOpen() const
{
    return m_hwnd && IsWindowVisible(m_hwnd);
}

void SettingsUI::Open()
{
    if (!m_classRegistered)
    {
        WNDCLASSW wc = {};
        wc.style = CS_DBLCLKS;
        wc.hInstance = m_hInst;
        wc.lpszClassName = L"WinPieSettingsWnd";
        wc.lpfnWndProc = WndProc;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(m_hInst, L"IDI_APP");
        RegisterClassW(&wc);
        m_classRegistered = true;
    }

    if (!m_hwnd)
    {
        int w = 960;
        int h = 680;
        int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
        m_hwnd = CreateWindowExW(0, L"WinPieSettingsWnd", L"WinPie Settings",
            WS_OVERLAPPEDWINDOW, x, y, w, h, nullptr, nullptr, m_hInst, this);
        ApplyWindows11Style();
    }

    m_browseFolder = g_Config.Settings().rootFolder;
    RefreshMenuBrowser();

    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

void SettingsUI::Close()
{
    if (m_hwnd)
    {
        ShowWindow(m_hwnd, SW_HIDE);
    }
}

void SettingsUI::OnSystemThemeChanged()
{
    if (m_hwnd)
    {
        ApplyWindows11Style();
        InvalidateRect(m_hwnd, nullptr, FALSE);
    }
}

void SettingsUI::ApplyWindows11Style()
{
    if (!m_hwnd)
    {
        return;
    }
    BOOL dark = WinSystemInfo::IsSystemLightTheme() ? FALSE : TRUE;
    if (FAILED(DwmSetWindowAttribute(m_hwnd, kDwmwaUseImmersiveDarkMode, &dark, sizeof(dark))))
    {
        DwmSetWindowAttribute(m_hwnd, 19, &dark, sizeof(dark));
    }

    DWORD corner = kDwmwcpRound;
    DwmSetWindowAttribute(m_hwnd, kDwmwaWindowCornerPreference, &corner, sizeof(corner));

    DWORD backdrop = kDwmsbtMainWindow;
    if (SUCCEEDED(DwmSetWindowAttribute(m_hwnd, kDwmwaSystemBackdropType, &backdrop, sizeof(backdrop))))
    {
        m_micaEnabled = true;
        MARGINS m = { -1, -1, -1, -1 };
        DwmExtendFrameIntoClientArea(m_hwnd, &m);
    }
    else
    {
        m_micaEnabled = false;
    }
}

bool SettingsUI::EnsureRenderTarget()
{
    if (m_rt)
    {
        return true;
    }
    if (!m_hwnd || !m_d2dFactory)
    {
        return false;
    }
    RECT rc = {};
    GetClientRect(m_hwnd, &rc);
    D2D1_SIZE_U sz = D2D1::SizeU(std::max(1L, rc.right - rc.left), std::max(1L, rc.bottom - rc.top));
    D2D1_RENDER_TARGET_PROPERTIES rtp = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
    D2D1_HWND_RENDER_TARGET_PROPERTIES hrtp = D2D1::HwndRenderTargetProperties(m_hwnd, sz);

    HRESULT hr = m_d2dFactory->CreateHwndRenderTarget(rtp, hrtp, &m_rt);
    if (SUCCEEDED(hr))
    {
        m_rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        m_rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    }
    return SUCCEEDED(hr);
}

void SettingsUI::DiscardRenderTarget()
{
    if (m_rt)
    {
        g_Icons.ClearCacheForTarget(m_rt.Get());
    }
    m_rt.Reset();
}

LRESULT CALLBACK SettingsUI::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    SettingsUI* self = reinterpret_cast<SettingsUI*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    if (msg == WM_CREATE)
    {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        self = reinterpret_cast<SettingsUI*>(cs->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)self);
        return 0;
    }
    if (self)
    {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT SettingsUI::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        if (m_rt)
        {
            UINT w = LOWORD(lParam);
            UINT h = HIWORD(lParam);
            if (w > 0 && h > 0)
            {
                m_rt->Resize(D2D1::SizeU(w, h));
            }
        }
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return 0;
    case WM_PAINT:
    {
        PAINTSTRUCT ps = {};
        BeginPaint(m_hwnd, &ps);
        Render();
        EndPaint(m_hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        m_mouse = { (float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam) };
        if (m_draggingThemeText && m_editingThemeName)
        {
            m_caretPos = HitTestThemeNameChar(m_mouse.x);
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }
        if (m_draggingSlider >= 0 && m_draggingSlider < (int)m_sliders.size())
        {
            const auto& sl = m_sliders[m_draggingSlider];
            float t = std::clamp((m_mouse.x - sl.trackRect.left) / std::max(1.0f, sl.trackRect.right - sl.trackRect.left), 0.0f, 1.0f);
            float v = sl.minVal + (sl.maxVal - sl.minVal) * t;
            if (sl.onChange)
            {
                sl.onChange(v);
            }
        }
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_CHAR:
        if (m_editingThemeName && !m_bindingHotkey)
        {
            wchar_t ch = (wchar_t)wParam;
            if (ch < 32)
            {
                return 0;
            }
            DeleteSelectionInThemeName();
            if (m_themeNameBuffer.size() < 40)
            {
                m_themeNameBuffer.insert((size_t)m_caretPos, 1, ch);
                m_caretPos++;
                m_selAnchor = m_caretPos;
                ApplyThemeNameEdit();
            }
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }
        return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (m_editingThemeName && !m_bindingHotkey)
        {
            bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            int len = (int)m_themeNameBuffer.size();

            if (ctrl && wParam == 'A')
            {
                m_selAnchor = 0;
                m_caretPos = len;
            }
            else if (ctrl && wParam == 'C')
            {
                CopySelectionToClipboard();
            }
            else if (ctrl && wParam == 'X')
            {
                CopySelectionToClipboard();
                DeleteSelectionInThemeName();
                ApplyThemeNameEdit();
            }
            else if (ctrl && wParam == 'V')
            {
                PasteFromClipboard();
            }
            else if (wParam == VK_LEFT)
            {
                if (!shift && m_caretPos != m_selAnchor)
                {
                    m_caretPos = std::min(m_caretPos, m_selAnchor);
                }
                else
                {
                    m_caretPos = std::max(0, m_caretPos - 1);
                }
                if (!shift)
                {
                    m_selAnchor = m_caretPos;
                }
            }
            else if (wParam == VK_RIGHT)
            {
                if (!shift && m_caretPos != m_selAnchor)
                {
                    m_caretPos = std::max(m_caretPos, m_selAnchor);
                }
                else
                {
                    m_caretPos = std::min(len, m_caretPos + 1);
                }
                if (!shift)
                {
                    m_selAnchor = m_caretPos;
                }
            }
            else if (wParam == VK_HOME)
            {
                m_caretPos = 0;
                if (!shift)
                {
                    m_selAnchor = 0;
                }
            }
            else if (wParam == VK_END)
            {
                m_caretPos = len;
                if (!shift)
                {
                    m_selAnchor = len;
                }
            }
            else if (wParam == VK_BACK)
            {
                if (m_caretPos != m_selAnchor)
                {
                    DeleteSelectionInThemeName();
                    ApplyThemeNameEdit();
                }
                else if (m_caretPos > 0)
                {
                    m_themeNameBuffer.erase((size_t)(m_caretPos - 1), 1);
                    m_caretPos--;
                    m_selAnchor = m_caretPos;
                    ApplyThemeNameEdit();
                }
            }
            else if (wParam == VK_DELETE)
            {
                if (m_caretPos != m_selAnchor)
                {
                    DeleteSelectionInThemeName();
                    ApplyThemeNameEdit();
                }
                else if (m_caretPos < len)
                {
                    m_themeNameBuffer.erase((size_t)m_caretPos, 1);
                    ApplyThemeNameEdit();
                }
            }
            else if (wParam == VK_RETURN || wParam == VK_ESCAPE)
            {
                m_editingThemeName = false;
            }
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }
        if (m_bindingHotkey)
        {
            UINT vk = (UINT)wParam;
            if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU ||
                vk == VK_LSHIFT || vk == VK_RSHIFT ||
                vk == VK_LCONTROL || vk == VK_RCONTROL ||
                vk == VK_LMENU || vk == VK_RMENU ||
                vk == VK_LWIN || vk == VK_RWIN)
            {
                return 0;
            }
            UINT mods = 0;
            if (GetKeyState(VK_CONTROL) & 0x8000)
            {
                mods |= MOD_CONTROL;
            }
            if (GetKeyState(VK_MENU) & 0x8000)
            {
                mods |= MOD_ALT;
            }
            if (GetKeyState(VK_SHIFT) & 0x8000)
            {
                mods |= MOD_SHIFT;
            }
            if ((GetKeyState(VK_LWIN) & 0x8000) || (GetKeyState(VK_RWIN) & 0x8000))
            {
                mods |= MOD_WIN;
            }
            if (vk == VK_ESCAPE && mods == 0)
            {
                m_bindingHotkey = false;
                g_App.ReRegisterHotkey();
                InvalidateRect(m_hwnd, nullptr, FALSE);
                return 0;
            }
            g_Config.Settings().hotkeyModifiers = mods;
            g_Config.Settings().hotkeyVk = vk;
            g_Config.SaveSettings();
            m_bindingHotkey = false;
            g_App.ReRegisterHotkey();
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }
        return 0;
    case WM_LBUTTONDBLCLK:
    {
        m_mouse = { (float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam) };
        if (m_tab == SettingsTab::ThemeStudio && FluentUI::PtInRectF(m_mouse, m_themeInputRect))
        {
            m_editingThemeName = true;
            m_selAnchor = 0;
            m_caretPos = (int)m_themeNameBuffer.size();
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        if (m_bindingHotkey)
        {
            m_bindingHotkey = false;
            g_App.ReRegisterHotkey();
        }
        m_mouse = { (float)GET_X_LPARAM(lParam), (float)GET_Y_LPARAM(lParam) };
        if (m_tab == SettingsTab::ThemeStudio && FluentUI::PtInRectF(m_mouse, m_themeInputRect))
        {
            m_editingThemeName = true;
            m_draggingThemeText = true;
            SetCapture(m_hwnd);
            int idx = HitTestThemeNameChar(m_mouse.x);
            m_caretPos = idx;
            if (!(GetKeyState(VK_SHIFT) & 0x8000))
            {
                m_selAnchor = idx;
            }
            InvalidateRect(m_hwnd, nullptr, FALSE);
            return 0;
        }
        m_editingThemeName = false;
        for (int i = 0; i < (int)m_sliders.size(); ++i)
        {
            D2D1_RECT_F hitRc = m_sliders[i].trackRect;
            hitRc.top -= 8.0f;
            hitRc.bottom += 8.0f;
            if (FluentUI::PtInRectF(m_mouse, hitRc))
            {
                m_draggingSlider = i;
                SetCapture(m_hwnd);
                float t = std::clamp((m_mouse.x - m_sliders[i].trackRect.left) /
                    std::max(1.0f, m_sliders[i].trackRect.right - m_sliders[i].trackRect.left), 0.0f, 1.0f);
                float v = m_sliders[i].minVal + (m_sliders[i].maxVal - m_sliders[i].minVal) * t;
                if (m_sliders[i].onChange)
                {
                    m_sliders[i].onChange(v);
                }
                InvalidateRect(m_hwnd, nullptr, FALSE);
                return 0;
            }
        }
        auto hitsCopy = m_hits;
        for (int i = (int)hitsCopy.size() - 1; i >= 0; --i)
        {
            if (FluentUI::PtInRectF(m_mouse, hitsCopy[i].rect))
            {
                if (hitsCopy[i].onClick)
                {
                    hitsCopy[i].onClick();
                }
                InvalidateRect(m_hwnd, nullptr, FALSE);
                return 0;
            }
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (m_draggingThemeText)
        {
            m_draggingThemeText = false;
            ReleaseCapture();
        }
        if (m_draggingSlider >= 0)
        {
            m_draggingSlider = -1;
            ReleaseCapture();
            g_Config.SaveSettings();
            InvalidateRect(m_hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL:
    {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        m_scrollY = std::clamp(m_scrollY - (float)delta * 0.45f, 0.0f, m_maxScrollY);
        InvalidateRect(m_hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_CLOSE:
        if (m_bindingHotkey)
        {
            m_bindingHotkey = false;
            g_App.ReRegisterHotkey();
        }
        ShowWindow(m_hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(m_hwnd, msg, wParam, lParam);
}

void SettingsUI::AddHit(D2D1_RECT_F rc, std::function<void()> fn)
{
    m_hits.push_back({ rc, 0, 0, std::move(fn) });
}

void SettingsUI::AddSlider(D2D1_RECT_F trackRc, float minV, float maxV, std::function<void(float)> fn)
{
    m_sliders.push_back({ trackRc, minV, maxV, std::move(fn) });
}

void SettingsUI::DrawTextLeft(const std::wstring& text, D2D1_RECT_F rc, IDWriteTextFormat* fmt, const ColorRGBA& col)
{
    fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    ComPtr<ID2D1SolidColorBrush> br;
    m_rt->CreateSolidColorBrush(col.ToD2D(), &br);
    m_rt->DrawTextW(text.c_str(), (UINT32)text.size(), fmt, rc, br.Get());
}

void SettingsUI::DrawRowHeader(const FluentPalette& pal, D2D1_RECT_F cardRc, const std::wstring& title, const std::wstring& desc)
{
    DrawTextLeft(title, D2D1::RectF(cardRc.left + 18.0f, cardRc.top + 8.0f, cardRc.right - 220.0f, cardRc.top + 32.0f),
        m_fontH2.Get(), pal.textPrimary);
    DrawTextLeft(desc, D2D1::RectF(cardRc.left + 18.0f, cardRc.top + 30.0f, cardRc.right - 220.0f, cardRc.bottom - 8.0f),
        m_fontSmall.Get(), pal.textSecondary);
}

PieTheme SettingsUI::EnsureEditableCustomTheme()
{
    PieTheme active = g_Themes.GetActiveTheme();
    if (!active.isBuiltIn)
    {
        return active;
    }
    std::wstring newId = g_Themes.CreateCustomTheme(active.name + L" Custom", active);
    return g_Themes.GetActiveTheme();
}

void SettingsUI::ApplyThemeNameEdit()
{
    PieTheme t = EnsureEditableCustomTheme();
    t.name = m_themeNameBuffer.empty() ? L"Custom Theme" : m_themeNameBuffer;
    g_Themes.UpdateCustomTheme(t);
}

void SettingsUI::DeleteSelectionInThemeName()
{
    if (m_caretPos == m_selAnchor)
    {
        return;
    }
    int a = std::min(m_caretPos, m_selAnchor);
    int b = std::max(m_caretPos, m_selAnchor);
    m_themeNameBuffer.erase((size_t)a, (size_t)(b - a));
    m_caretPos = a;
    m_selAnchor = a;
}

int SettingsUI::HitTestThemeNameChar(float clientX)
{
    if (!m_dwFactory || !m_fontBody)
    {
        return (int)m_themeNameBuffer.size();
    }
    ComPtr<IDWriteTextLayout> layout;
    m_dwFactory->CreateTextLayout(m_themeNameBuffer.c_str(), (UINT32)m_themeNameBuffer.size(),
        m_fontBody.Get(), 4000.0f, 32.0f, &layout);
    if (!layout)
    {
        return (int)m_themeNameBuffer.size();
    }
    layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    BOOL isTrailing = FALSE;
    BOOL isInside = FALSE;
    DWRITE_HIT_TEST_METRICS metrics = {};
    float relX = std::max(0.0f, clientX - (m_themeInputRect.left + 10.0f));
    layout->HitTestPoint(relX, 10.0f, &isTrailing, &isInside, &metrics);
    int pos = (int)metrics.textPosition + (isTrailing ? 1 : 0);
    return std::clamp(pos, 0, (int)m_themeNameBuffer.size());
}

void SettingsUI::CopySelectionToClipboard()
{
    if (m_caretPos == m_selAnchor)
    {
        return;
    }
    int a = std::min(m_caretPos, m_selAnchor);
    int b = std::max(m_caretPos, m_selAnchor);
    std::wstring sel = m_themeNameBuffer.substr((size_t)a, (size_t)(b - a));
    if (OpenClipboard(m_hwnd))
    {
        EmptyClipboard();
        size_t bytes = (sel.size() + 1) * sizeof(wchar_t);
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (hMem)
        {
            void* ptr = GlobalLock(hMem);
            if (ptr)
            {
                memcpy(ptr, sel.c_str(), bytes);
                GlobalUnlock(hMem);
                SetClipboardData(CF_UNICODETEXT, hMem);
            }
        }
        CloseClipboard();
    }
}

void SettingsUI::PasteFromClipboard()
{
    if (!OpenClipboard(m_hwnd))
    {
        return;
    }
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData)
    {
        const wchar_t* txt = static_cast<const wchar_t*>(GlobalLock(hData));
        if (txt)
        {
            std::wstring clean;
            for (const wchar_t* p = txt; *p; ++p)
            {
                if (*p >= 32)
                {
                    clean.push_back(*p);
                }
            }
            GlobalUnlock(hData);
            if (!clean.empty())
            {
                DeleteSelectionInThemeName();
                size_t space = (m_themeNameBuffer.size() < 40) ? (40 - m_themeNameBuffer.size()) : 0;
                if (clean.size() > space)
                {
                    clean.resize(space);
                }
                m_themeNameBuffer.insert((size_t)m_caretPos, clean);
                m_caretPos += (int)clean.size();
                m_selAnchor = m_caretPos;
                ApplyThemeNameEdit();
            }
        }
    }
    CloseClipboard();
}

void SettingsUI::RefreshMenuBrowser()
{
    if (m_browseFolder.empty())
    {
        m_browseFolder = g_Config.Settings().rootFolder;
    }
    m_browseItems = g_Config.LoadItemsFromFolder(m_browseFolder);
    if (m_selectedItemIdx >= (int)m_browseItems.size())
    {
        m_selectedItemIdx = m_browseItems.empty() ? -1 : 0;
    }
    if (m_selectedItemIdx < 0 && !m_browseItems.empty())
    {
        m_selectedItemIdx = 0;
    }
}

void SettingsUI::CreateNewCategoryFolder()
{
    std::error_code ec;
    fs::path base(m_browseFolder);
    for (int i = 1; i < 100; ++i)
    {
        fs::path candidate = base / (L"Category " + std::to_wstring(i));
        if (!fs::exists(candidate, ec))
        {
            fs::create_directories(candidate, ec);
            break;
        }
    }
    RefreshMenuBrowser();
    g_Overlay.OnThemeOrSettingsChanged();
}

void SettingsUI::AddAppShortcutToCurrentFolder()
{
    std::wstring exePath;
    if (!FluentUI::OpenFileDialog(m_hwnd, L"Programs & Shortcuts (*.exe;*.lnk)\0*.exe;*.lnk\0All Files\0*.*\0", exePath))
    {
        return;
    }
    fs::path src(exePath);
    fs::path dstDir(m_browseFolder);
    if (_wcsicmp(src.extension().c_str(), L".lnk") == 0)
    {
        std::error_code ec;
        fs::copy_file(src, dstDir / src.filename(), fs::copy_options::overwrite_existing, ec);
    }
    else
    {
        fs::path lnkPath = dstDir / (src.stem().wstring() + L".lnk");
        IShellLinkW* sl = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sl))))
        {
            sl->SetPath(exePath.c_str());
            sl->SetWorkingDirectory(src.parent_path().c_str());
            IPersistFile* pf = nullptr;
            if (SUCCEEDED(sl->QueryInterface(IID_PPV_ARGS(&pf))))
            {
                pf->Save(lnkPath.c_str(), TRUE);
                pf->Release();
            }
            sl->Release();
        }
    }
    RefreshMenuBrowser();
    g_Overlay.OnThemeOrSettingsChanged();
}

void SettingsUI::DeleteSelectedMenuItem()
{
    if (m_selectedItemIdx < 0 || m_selectedItemIdx >= (int)m_browseItems.size())
    {
        return;
    }
    const PieItem item = m_browseItems[m_selectedItemIdx];
    std::wstring prompt = item.isCategory
        ? (L"Delete category folder '" + item.label + L"' and all items inside it?")
        : (L"Delete '" + item.label + L"' from menu?");
    if (MessageBoxW(m_hwnd, prompt.c_str(), L"WinPie", MB_YESNO | MB_ICONWARNING) != IDYES)
    {
        return;
    }
    std::error_code ec;
    if (item.isCategory)
    {
        fs::remove_all(item.path, ec);
    }
    else
    {
        fs::remove(item.path, ec);
    }
    g_Config.ClearIconForPath(item.path);
    RefreshMenuBrowser();
    g_Overlay.OnThemeOrSettingsChanged();
}

void SettingsUI::Render()
{
    if (!EnsureRenderTarget())
    {
        return;
    }

    m_hits.clear();
    m_sliders.clear();

    FluentPalette pal = FluentPalette::FromSystem();
    D2D1_SIZE_F sz = m_rt->GetSize();

    m_rt->BeginDraw();
    if (m_micaEnabled)
    {
        m_rt->Clear(D2D1::ColorF(0, 0, 0, 0));
    }
    else
    {
        ColorRGBA bg = pal.isLight
            ? ColorRGBA::FromRGBA(243, 244, 248, 255)
            : ColorRGBA::FromRGBA(28, 30, 36, 255);
        m_rt->Clear(bg.ToD2D());
    }

    RenderSidebar(pal);

    float contentX = 236.0f;
    float contentW = std::max(320.0f, sz.width - contentX - 28.0f);
    float startY = 24.0f - m_scrollY;

    m_rt->PushAxisAlignedClip(D2D1::RectF(contentX - 4.0f, 0.0f, sz.width, sz.height), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    switch (m_tab)
    {
    case SettingsTab::General:
        RenderGeneralTab(pal, contentX, startY, contentW);
        break;
    case SettingsTab::Themes:
        RenderThemesTab(pal, contentX, startY, contentW);
        break;
    case SettingsTab::ThemeStudio:
        RenderStudioTab(pal, contentX, startY, contentW);
        break;
    case SettingsTab::MenuIcons:
        RenderMenuIconsTab(pal, contentX, startY, contentW);
        break;
    }

    m_rt->PopAxisAlignedClip();

    HRESULT hr = m_rt->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET)
    {
        DiscardRenderTarget();
    }
}

void SettingsUI::RenderSidebar(const FluentPalette& pal)
{
    D2D1_SIZE_F sz = m_rt->GetSize();

    DrawTextLeft(L"WinPie", D2D1::RectF(24.0f, 20.0f, 200.0f, 52.0f), m_fontH1.Get(), pal.textPrimary);
    DrawTextLeft(L"Fluent Radial Launcher", D2D1::RectF(24.0f, 50.0f, 210.0f, 70.0f), m_fontSmall.Get(), pal.textSecondary);

    struct NavItem
    {
        SettingsTab tab;
        wchar_t glyph;
        const wchar_t* label;
    };
    NavItem items[4] = {
        { SettingsTab::General,     0xE713, L"General" },
        { SettingsTab::Themes,      0xE790, L"Themes" },
        { SettingsTab::ThemeStudio, 0xE70F, L"Theme Studio" },
        { SettingsTab::MenuIcons,   0xE8B7, L"Menu & Icons" }
    };

    float y = 92.0f;
    for (const auto& nav : items)
    {
        D2D1_RECT_F rc = D2D1::RectF(14.0f, y, 212.0f, y + 40.0f);
        bool active = (m_tab == nav.tab);
        bool hover = FluentUI::PtInRectF(m_mouse, rc);

        if (active || hover)
        {
            ComPtr<ID2D1SolidColorBrush> br;
            m_rt->CreateSolidColorBrush(pal.sidebarActive.ToD2D(active ? 1.0f : 0.65f), &br);
            m_rt->FillRoundedRectangle(D2D1::RoundedRect(rc, 6.0f, 6.0f), br.Get());
        }
        if (active)
        {
            ComPtr<ID2D1SolidColorBrush> accBr;
            m_rt->CreateSolidColorBrush(pal.accent.ToD2D(), &accBr);
            m_rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(rc.left + 2.0f, rc.top + 10.0f, rc.left + 5.5f, rc.bottom - 10.0f), 2.0f, 2.0f), accBr.Get());
        }

        D2DDraw::FluentGlyph(m_rt.Get(), m_dwFactory.Get(), nav.glyph, { rc.left + 24.0f, (rc.top + rc.bottom) * 0.5f }, 15.0f,
            active ? pal.accent : pal.textPrimary, 1.0f);
        DrawTextLeft(nav.label, D2D1::RectF(rc.left + 44.0f, rc.top, rc.right - 8.0f, rc.bottom), m_fontBody.Get(), pal.textPrimary);

        SettingsTab target = nav.tab;
        AddHit(rc, [this, target]()
        {
            m_tab = target;
            m_scrollY = 0.0f;
            if (target == SettingsTab::ThemeStudio)
            {
                m_previewRadialMode = (g_Config.Settings().mode == MenuMode::RadialPie);
            }
            if (target == SettingsTab::MenuIcons)
            {
                RefreshMenuBrowser();
            }
        });
        y += 46.0f;
    }

    D2D1_RECT_F ghBtn = D2D1::RectF(18.0f, sz.height - 108.0f, 206.0f, sz.height - 70.0f);
    bool ghHover = FluentUI::PtInRectF(m_mouse, ghBtn);
    FluentUI::DrawButton(m_rt.Get(), m_fontBody.Get(), ghBtn, L"", pal, false, ghHover);
    {
        float cx = ghBtn.left + 68.0f;
        float cy = (ghBtn.top + ghBtn.bottom) * 0.5f;
        ComPtr<ID2D1SolidColorBrush> ghBr;
        m_rt->CreateSolidColorBrush(pal.textPrimary.ToD2D(), &ghBr);
        m_rt->FillEllipse(D2D1::Ellipse({ cx, cy }, 9.0f, 9.0f), ghBr.Get());

        ColorRGBA cutCol = ghHover ? pal.controlHover : pal.controlFill;
        cutCol.a = 1.0f;
        ComPtr<ID2D1SolidColorBrush> cutBr;
        m_rt->CreateSolidColorBrush(cutCol.ToD2D(), &cutBr);

        m_rt->FillEllipse(D2D1::Ellipse({ cx, cy + 0.8f }, 5.0f, 4.2f), cutBr.Get());
        D2D1_POINT_2F earL[3] = { { cx - 4.5f, cy - 1.5f }, { cx - 4.0f, cy - 5.5f }, { cx - 1.0f, cy - 3.2f } };
        D2D1_POINT_2F earR[3] = { { cx + 4.5f, cy - 1.5f }, { cx + 4.0f, cy - 5.5f }, { cx + 1.0f, cy - 3.2f } };
        ComPtr<ID2D1PathGeometry> ears;
        if (SUCCEEDED(m_d2dFactory->CreatePathGeometry(&ears)))
        {
            ComPtr<ID2D1GeometrySink> sink;
            if (SUCCEEDED(ears->Open(&sink)))
            {
                sink->BeginFigure(earL[0], D2D1_FIGURE_BEGIN_FILLED);
                sink->AddLine(earL[1]);
                sink->AddLine(earL[2]);
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                sink->BeginFigure(earR[0], D2D1_FIGURE_BEGIN_FILLED);
                sink->AddLine(earR[1]);
                sink->AddLine(earR[2]);
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                sink->Close();
                m_rt->FillGeometry(ears.Get(), cutBr.Get());
            }
        }
        m_rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx - 2.6f, cy + 3.5f, cx + 2.6f, cy + 9.2f), 1.5f, 1.5f), cutBr.Get());
        DrawTextLeft(L"GitHub", D2D1::RectF(cx + 16.0f, ghBtn.top, ghBtn.right - 12.0f, ghBtn.bottom), m_fontBody.Get(), pal.textPrimary);
    }
    AddHit(ghBtn, []()
    {
        ShellExecuteW(nullptr, L"open", L"https://github.com/weaponsmg1/winpie", nullptr, nullptr, SW_SHOWNORMAL);
    });

    D2D1_RECT_F testBtn = D2D1::RectF(18.0f, sz.height - 62.0f, 206.0f, sz.height - 24.0f);
    FluentUI::DrawButton(m_rt.Get(), m_fontBody.Get(), testBtn, L"Test Menu Now", pal, true, FluentUI::PtInRectF(m_mouse, testBtn));
    AddHit(testBtn, []()
    {
        g_Overlay.Show();
    });
}

void SettingsUI::RenderGeneralTab(const FluentPalette& pal, float x, float y, float w)
{
    auto& s = g_Config.Settings();

    DrawTextLeft(L"General", D2D1::RectF(x, y, x + w, y + 36.0f), m_fontH1.Get(), pal.textPrimary);
    y += 48.0f;

    D2D1_RECT_F modeCard = D2D1::RectF(x, y, x + w, y + 72.0f);
    FluentUI::DrawCard(m_rt.Get(), modeCard, pal);
    DrawRowHeader(pal, modeCard, L"Menu Style", L"Choose between nested Node Chain (Fly-Pie) or Radial Pie");
    D2D1_RECT_F btnNode = D2D1::RectF(modeCard.right - 238.0f, y + 18.0f, modeCard.right - 126.0f, y + 54.0f);
    D2D1_RECT_F btnPie = D2D1::RectF(modeCard.right - 120.0f, y + 18.0f, modeCard.right - 16.0f, y + 54.0f);
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnNode, L"Node Chain", pal, s.mode == MenuMode::NodeChain, FluentUI::PtInRectF(m_mouse, btnNode));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnPie, L"Radial Pie", pal, s.mode == MenuMode::RadialPie, FluentUI::PtInRectF(m_mouse, btnPie));
    AddHit(btnNode, [&]()
    {
        g_Config.Settings().mode = MenuMode::NodeChain;
        g_Config.SaveSettings();
        g_Overlay.OnThemeOrSettingsChanged();
    });
    AddHit(btnPie, [&]()
    {
        g_Config.Settings().mode = MenuMode::RadialPie;
        g_Config.SaveSettings();
        g_Overlay.OnThemeOrSettingsChanged();
    });
    y += 82.0f;

    D2D1_RECT_F posCard = D2D1::RectF(x, y, x + w, y + 72.0f);
    FluentUI::DrawCard(m_rt.Get(), posCard, pal);
    DrawRowHeader(pal, posCard, L"Open Position", L"Spawn menu at mouse cursor or center of active monitor");
    D2D1_RECT_F btnCur = D2D1::RectF(posCard.right - 238.0f, y + 18.0f, posCard.right - 126.0f, y + 54.0f);
    D2D1_RECT_F btnCtr = D2D1::RectF(posCard.right - 120.0f, y + 18.0f, posCard.right - 16.0f, y + 54.0f);
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnCur, L"At Cursor", pal, s.openPosition == OpenPosition::AtCursor, FluentUI::PtInRectF(m_mouse, btnCur));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnCtr, L"Screen Center", pal, s.openPosition == OpenPosition::ScreenCenter, FluentUI::PtInRectF(m_mouse, btnCtr));
    AddHit(btnCur, [&]()
    {
        g_Config.Settings().openPosition = OpenPosition::AtCursor;
        g_Config.SaveSettings();
    });
    AddHit(btnCtr, [&]()
    {
        g_Config.Settings().openPosition = OpenPosition::ScreenCenter;
        g_Config.SaveSettings();
    });
    y += 82.0f;

    D2D1_RECT_F hkCard = D2D1::RectF(x, y, x + w, y + 76.0f);
    FluentUI::DrawCard(m_rt.Get(), hkCard, pal);
    std::wstring hkDesc = m_bindingHotkey
        ? L"Press any key combination... (Esc to cancel)"
        : (L"Current: " + ConfigManager::FormatHotkey(s.hotkeyModifiers, s.hotkeyVk));
    DrawRowHeader(pal, hkCard, L"Activation Hotkey", hkDesc);

    D2D1_RECT_F bindBtn = D2D1::RectF(hkCard.right - 318.0f, y + 20.0f, hkCard.right - 204.0f, y + 56.0f);
    std::wstring bindLbl = m_bindingHotkey ? L"Press keys..." : L"Bind Hotkey";
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), bindBtn, bindLbl, pal, true, FluentUI::PtInRectF(m_mouse, bindBtn));
    AddHit(bindBtn, [this]()
    {
        m_bindingHotkey = true;
        g_App.UnregisterHotkey();
        SetFocus(m_hwnd);
    });

    struct HkPreset
    {
        UINT mods;
        UINT vk;
        const wchar_t* label;
    };
    HkPreset presets[2] = {
        { MOD_ALT, VK_SPACE, L"Alt+Space" },
        { MOD_CONTROL, VK_SPACE, L"Ctrl+Space" }
    };
    float bx = hkCard.right - 196.0f;
    for (const auto& pr : presets)
    {
        D2D1_RECT_F brc = D2D1::RectF(bx, y + 20.0f, bx + 88.0f, y + 56.0f);
        bool sel = (!m_bindingHotkey && s.hotkeyModifiers == pr.mods && s.hotkeyVk == pr.vk);
        FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), brc, pr.label, pal, sel, FluentUI::PtInRectF(m_mouse, brc));
        UINT m = pr.mods;
        UINT v = pr.vk;
        AddHit(brc, [m, v]()
        {
            g_Config.Settings().hotkeyModifiers = m;
            g_Config.Settings().hotkeyVk = v;
            g_Config.SaveSettings();
            g_App.ReRegisterHotkey();
        });
        bx += 94.0f;
    }
    y += 86.0f;

    auto drawSliderRow = [&](const std::wstring& title, const std::wstring& desc, float val, float minV, float maxV, std::function<void(float)> fn)
    {
        D2D1_RECT_F rc = D2D1::RectF(x, y, x + w, y + 68.0f);
        FluentUI::DrawCard(m_rt.Get(), rc, pal);
        DrawRowHeader(pal, rc, title, desc);
        D2D1_RECT_F tr = D2D1::RectF(rc.right - 200.0f, y + 24.0f, rc.right - 22.0f, y + 44.0f);
        int idx = (int)m_sliders.size();
        FluentUI::DrawSlider(m_rt.Get(), tr, val, minV, maxV, pal, m_draggingSlider == idx);
        AddSlider(tr, minV, maxV, std::move(fn));
        y += 76.0f;
    };

    wchar_t buf[64] = {};
    swprintf_s(buf, L"Scale factor: %.0f%%", s.menuScale * 100.0f);
    drawSliderRow(L"Menu Scale", buf, s.menuScale, 0.75f, 1.40f, [](float v)
    {
        g_Config.Settings().menuScale = v;
        g_Overlay.OnThemeOrSettingsChanged();
    });

    swprintf_s(buf, L"Speed multiplier: %.1fx", s.animSpeed);
    drawSliderRow(L"Animation Speed", buf, s.animSpeed, 0.5f, 2.0f, [](float v)
    {
        g_Config.Settings().animSpeed = v;
    });

    swprintf_s(buf, L"Dimming opacity: %.0f%%", s.backdropOpacity * 100.0f);
    drawSliderRow(L"Backdrop Dim", buf, s.backdropOpacity, 0.0f, 0.80f, [](float v)
    {
        g_Config.Settings().backdropOpacity = v;
        g_Overlay.OnThemeOrSettingsChanged();
    });

    auto drawToggleRow = [&](const std::wstring& title, const std::wstring& desc, bool on, std::function<void()> fn)
    {
        D2D1_RECT_F rc = D2D1::RectF(x, y, x + w, y + 64.0f);
        FluentUI::DrawCard(m_rt.Get(), rc, pal);
        DrawRowHeader(pal, rc, title, desc);
        D2D1_RECT_F tr = D2D1::RectF(rc.right - 64.0f, y + 20.0f, rc.right - 18.0f, y + 44.0f);
        FluentUI::DrawToggle(m_rt.Get(), tr, on, pal, FluentUI::PtInRectF(m_mouse, tr));
        AddHit(tr, std::move(fn));
        y += 72.0f;
    };

    drawToggleRow(L"Show Labels Under Nodes", L"Display item names beneath circular bubbles in Node Chain mode", s.showLabelsOnNodes, []()
    {
        g_Config.Settings().showLabelsOnNodes = !g_Config.Settings().showLabelsOnNodes;
        g_Config.SaveSettings();
        g_Overlay.OnThemeOrSettingsChanged();
    });

    drawToggleRow(L"Start with Windows", L"Launch WinPie automatically when signing into Windows", g_Tray.IsInStartup(), []()
    {
        g_Tray.ToggleStartup(false);
    });

    D2D1_RECT_F folderCard = D2D1::RectF(x, y, x + w, y + 68.0f);
    FluentUI::DrawCard(m_rt.Get(), folderCard, pal);
    DrawRowHeader(pal, folderCard, L"Menu Folder", s.rootFolder);
    D2D1_RECT_F changeBtn = D2D1::RectF(folderCard.right - 252.0f, y + 16.0f, folderCard.right - 144.0f, y + 52.0f);
    D2D1_RECT_F openBtn = D2D1::RectF(folderCard.right - 136.0f, y + 16.0f, folderCard.right - 18.0f, y + 52.0f);
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), changeBtn, L"Change...", pal, false, FluentUI::PtInRectF(m_mouse, changeBtn));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), openBtn, L"Open Folder", pal, false, FluentUI::PtInRectF(m_mouse, openBtn));
    AddHit(changeBtn, [this]()
    {
        std::wstring folder;
        if (FluentUI::PickFolderDialog(m_hwnd, folder))
        {
            g_Config.Settings().rootFolder = folder;
            g_Config.SaveSettings();
            m_browseFolder = folder;
            m_selectedItemIdx = -1;
            RefreshMenuBrowser();
            g_Overlay.OnThemeOrSettingsChanged();
        }
    });
    AddHit(openBtn, []()
    {
        ShellExecuteW(nullptr, L"open", g_Config.Settings().rootFolder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    });
    y += 96.0f;

    float contentHeight = (y + m_scrollY) - 24.0f;
    m_maxScrollY = std::max(0.0f, contentHeight - m_rt->GetSize().height + 30.0f);
}

void SettingsUI::RenderThemesTab(const FluentPalette& pal, float x, float y, float w)
{
    DrawTextLeft(L"Themes", D2D1::RectF(x, y, x + w, y + 36.0f), m_fontH1.Get(), pal.textPrimary);
    y += 48.0f;

    D2D1_RECT_F btnNew = D2D1::RectF(x, y, x + 158.0f, y + 36.0f);
    D2D1_RECT_F btnImp = D2D1::RectF(x + 168.0f, y, x + 296.0f, y + 36.0f);
    D2D1_RECT_F btnExp = D2D1::RectF(x + 306.0f, y, x + 434.0f, y + 36.0f);

    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnNew, L"+ New Custom Theme", pal, true, FluentUI::PtInRectF(m_mouse, btnNew));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnImp, L"Import JSON", pal, false, FluentUI::PtInRectF(m_mouse, btnImp));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnExp, L"Export Active", pal, false, FluentUI::PtInRectF(m_mouse, btnExp));

    AddHit(btnNew, [this]()
    {
        g_Themes.CreateCustomTheme(L"My Theme", g_Themes.GetActiveTheme());
        m_tab = SettingsTab::ThemeStudio;
        m_scrollY = 0.0f;
        g_Overlay.OnThemeOrSettingsChanged();
    });
    AddHit(btnImp, [this]()
    {
        std::wstring path;
        if (FluentUI::OpenFileDialog(m_hwnd, L"WinPie Theme (*.json)\0*.json\0All Files\0*.*\0", path))
        {
            if (g_Themes.ImportThemeFromFile(path))
            {
                g_Overlay.OnThemeOrSettingsChanged();
            }
        }
    });
    AddHit(btnExp, [this]()
    {
        PieTheme t = g_Themes.GetResolvedActiveTheme();
        std::wstring path;
        if (FluentUI::SaveFileDialog(m_hwnd, L"WinPie Theme (*.json)\0*.json\0", L"json", t.id + L".json", path))
        {
            g_Themes.ExportThemeToFile(t, path);
        }
    });

    y += 52.0f;

    const auto& themes = g_Themes.GetThemes();
    const std::wstring activeId = g_Config.Settings().activeThemeId;
    int cols = 2;
    float gap = 14.0f;
    float cardW = (w - gap) * 0.5f;
    float cardH = 104.0f;

    for (size_t i = 0; i < themes.size(); ++i)
    {
        int col = (int)(i % cols);
        int row = (int)(i / cols);
        float cx = x + col * (cardW + gap);
        float cy = y + row * (cardH + gap);

        PieTheme resolved = g_Themes.ResolveTheme(themes[i]);
        bool isActive = (themes[i].id == activeId);
        D2D1_RECT_F rc = D2D1::RectF(cx, cy, cx + cardW, cy + cardH);
        bool hover = FluentUI::PtInRectF(m_mouse, rc);

        FluentUI::DrawCard(m_rt.Get(), rc, pal, hover);
        if (isActive)
        {
            ComPtr<ID2D1SolidColorBrush> accBr;
            m_rt->CreateSolidColorBrush(pal.accent.ToD2D(), &accBr);
            m_rt->DrawRoundedRectangle(D2D1::RoundedRect(rc, 8.0f, 8.0f), accBr.Get(), 2.0f);
        }

        DrawTextLeft(themes[i].name, D2D1::RectF(cx + 16.0f, cy + 12.0f, cx + cardW - 76.0f, cy + 36.0f), m_fontH2.Get(), pal.textPrimary);
        std::wstring tag = themes[i].isBuiltIn ? L"Built-in" : L"Custom";
        DrawTextLeft(tag, D2D1::RectF(cx + 16.0f, cy + 34.0f, cx + 140.0f, cy + 52.0f), m_fontSmall.Get(), pal.textSecondary);

        ColorRGBA swatches[5] = {
            resolved.accentColor, resolved.surfaceColor, resolved.centerHubColor, resolved.trailColor, resolved.textColor
        };
        for (int sIdx = 0; sIdx < 5; ++sIdx)
        {
            float sx = cx + 18.0f + sIdx * 28.0f;
            float sy = cy + 64.0f;
            ComPtr<ID2D1SolidColorBrush> swBr;
            ColorRGBA c = swatches[sIdx];
            c.a = 1.0f;
            m_rt->CreateSolidColorBrush(c.ToD2D(), &swBr);
            m_rt->FillEllipse(D2D1::Ellipse({ sx + 10.0f, sy + 10.0f }, 10.0f, 10.0f), swBr.Get());
        }

        std::wstring tid = themes[i].id;
        AddHit(rc, [tid]()
        {
            g_Config.Settings().activeThemeId = tid;
            g_Config.SaveSettings();
            g_Overlay.OnThemeOrSettingsChanged();
        });

        if (!themes[i].isBuiltIn)
        {
            D2D1_RECT_F delBtn = D2D1::RectF(cx + cardW - 70.0f, cy + 14.0f, cx + cardW - 12.0f, cy + 40.0f);
            FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), delBtn, L"Delete", pal, false, FluentUI::PtInRectF(m_mouse, delBtn));
            AddHit(delBtn, [tid]()
            {
                g_Themes.DeleteCustomTheme(tid);
                g_Overlay.OnThemeOrSettingsChanged();
            });
        }
    }

    int rows = (int)((themes.size() + 1) / 2);
    float endY = y + rows * (cardH + gap) + 40.0f;
    m_maxScrollY = std::max(0.0f, (endY + m_scrollY) - m_rt->GetSize().height + 20.0f);
}

void SettingsUI::RenderStudioPreview(const FluentPalette& pal, const PieTheme& resolved, D2D1_RECT_F rc)
{
    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, 10.0f, 10.0f);

    ColorRGBA bgTop = ColorRGBA::Lerp(resolved.backdropColor, resolved.accentColor, 0.16f);
    bgTop.a = 0.88f;
    ColorRGBA bgBot = resolved.backdropColor;
    bgBot.a = 0.94f;

    D2D1_GRADIENT_STOP stops[2] = {
        { 0.0f, bgTop.ToD2D() },
        { 1.0f, bgBot.ToD2D() }
    };
    ComPtr<ID2D1GradientStopCollection> col;
    m_rt->CreateGradientStopCollection(stops, 2, &col);
    ComPtr<ID2D1LinearGradientBrush> bgBrush;
    m_rt->CreateLinearGradientBrush(
        D2D1::LinearGradientBrushProperties({ rc.left, rc.top }, { rc.right, rc.bottom }),
        col.Get(), &bgBrush);

    m_rt->FillRoundedRectangle(rr, bgBrush.Get());

    ComPtr<ID2D1SolidColorBrush> borderBr;
    m_rt->CreateSolidColorBrush(pal.cardBorder.ToD2D(), &borderBr);
    m_rt->DrawRoundedRectangle(rr, borderBr.Get(), 1.0f);

    m_rt->PushAxisAlignedClip(rc, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    float cx = (rc.left + rc.right) * 0.5f + (m_previewRadialMode ? 0.0f : 36.0f);
    float cy = (rc.top + rc.bottom) * 0.5f + 4.0f;
    float s = 0.62f;

    PieItem sampleItems[5] = {
        { L"System",  L"", true,  { IconKind::WinSystem, L"imageres.dll", 109 } },
        { L"Network", L"", true,  { IconKind::WinSystem, L"imageres.dll", 25  } },
        { L"Lock",    L"", false, { IconKind::WinSystem, L"imageres.dll", 54  } },
        { L"Display", L"", false, { IconKind::WinSystem, L"imageres.dll", 104 } },
        { L"Apps",    L"", true,  { IconKind::WinSystem, L"imageres.dll", 11  } }
    };
    int hoveredIdx = 1;

    if (!m_previewRadialMode)
    {
        D2D1_POINT_2F parentPt = { cx - 126.0f, cy + 44.0f };
        D2D1_POINT_2F hubPt = { cx, cy };

        ComPtr<ID2D1SolidColorBrush> trailBr;
        m_rt->CreateSolidColorBrush(resolved.trailColor.ToD2D(), &trailBr);
        m_rt->DrawLine(parentPt, hubPt, trailBr.Get(), resolved.trailWidth * s);

        ComPtr<ID2D1SolidColorBrush> sheenBr;
        m_rt->CreateSolidColorBrush(resolved.accentColor.ToD2D(0.40f), &sheenBr);
        m_rt->DrawLine(parentPt, hubPt, sheenBr.Get(), std::max(1.2f, resolved.trailWidth * 0.35f * s));

        float pr = 17.0f;
        D2DDraw::SoftShadowCircle(m_rt.Get(), parentPt, pr, 1.0f);
        ComPtr<ID2D1SolidColorBrush> ringBr;
        m_rt->CreateSolidColorBrush(resolved.borderColor.ToD2D(0.55f), &ringBr);
        m_rt->DrawEllipse(D2D1::Ellipse(parentPt, pr + 3.5f, pr + 3.5f), ringBr.Get(), 1.0f);
        D2DDraw::GlassCircle(m_rt.Get(), parentPt, pr, resolved.centerHubColor, resolved.borderColor, resolved.borderWidth * 0.8f, 1.0f);
        D2DDraw::FluentGlyph(m_rt.Get(), m_dwFactory.Get(), 0xE71D, parentPt, 14.0f, resolved.textColor, 1.0f);

        float ringR = resolved.ringRadius * s;
        float nodeR = resolved.nodeRadius * s;
        float baseAng = -1.5707963f;
        for (int i = 0; i < 5; ++i)
        {
            float ang = baseAng + (6.2831853f / 6.0f) * (float)i;
            bool hov = (i == hoveredIdx);
            float nr = nodeR * (hov ? 1.15f : 1.0f);
            D2D1_POINT_2F pos = {
                hubPt.x + std::cos(ang) * (ringR + (hov ? 4.0f : 0.0f)),
                hubPt.y + std::sin(ang) * (ringR + (hov ? 4.0f : 0.0f))
            };

            if (hov && resolved.glowIntensity > 0.01f)
            {
                D2D1_GRADIENT_STOP gStops[2] = {
                    { 0.45f, resolved.accentColor.ToD2D(0.45f * resolved.glowIntensity) },
                    { 1.00f, resolved.accentColor.ToD2D(0.0f) }
                };
                ComPtr<ID2D1GradientStopCollection> gCol;
                m_rt->CreateGradientStopCollection(gStops, 2, &gCol);
                ComPtr<ID2D1RadialGradientBrush> gBr;
                float gr = nr * 1.65f;
                m_rt->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(pos, { 0, 0 }, gr, gr), gCol.Get(), &gBr);
                m_rt->FillEllipse(D2D1::Ellipse(pos, gr, gr), gBr.Get());
            }

            D2DDraw::SoftShadowCircle(m_rt.Get(), pos, nr, 1.0f);
            ColorRGBA fill = hov ? ColorRGBA::Lerp(resolved.surfaceHoverColor, resolved.accentColor, 0.22f) : resolved.surfaceColor;
            ColorRGBA bord = hov ? resolved.accentColor : resolved.borderColor;
            D2DDraw::GlassCircle(m_rt.Get(), pos, nr, fill, bord, resolved.borderWidth + (hov ? 0.8f : 0.0f), 1.0f);
            D2DDraw::ItemIcon(m_rt.Get(), m_dwFactory.Get(), sampleItems[i], pos, nr * 1.15f, resolved.textColor, 1.0f);
        }

        float hubR = resolved.hubRadius * s;
        D2DDraw::SoftShadowCircle(m_rt.Get(), hubPt, hubR, 1.0f);
        D2DDraw::GlassCircle(m_rt.Get(), hubPt, hubR, resolved.centerHubColor,
            ColorRGBA::Lerp(resolved.borderColor, resolved.accentColor, 0.5f), resolved.borderWidth, 1.0f);
        m_fontSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        m_fontSmall->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        ComPtr<ID2D1SolidColorBrush> tBr;
        m_rt->CreateSolidColorBrush(resolved.textColor.ToD2D(), &tBr);
        m_rt->DrawTextW(L"Network", 7, m_fontSmall.Get(),
            D2D1::RectF(hubPt.x - hubR, hubPt.y - hubR, hubPt.x + hubR, hubPt.y + hubR), tBr.Get());
    }
    else
    {
        D2D1_POINT_2F hubPt = { cx, cy };
        float rIn = (resolved.hubRadius + 8.0f) * s;
        float rOut = (resolved.ringRadius + 58.0f) * s;
        float step = 6.2831853f / 5.0f;
        for (int i = 0; i < 5; ++i)
        {
            bool hov = (i == hoveredIdx);
            float mid = -1.5707963f + step * (float)i;
            float st = mid - step * 0.5f + 0.02f;
            float sw = step - 0.04f;
            ColorRGBA topF = hov ? ColorRGBA::Lerp(resolved.surfaceColor, resolved.accentColor, 0.55f) : resolved.surfaceColor;
            ColorRGBA botF = hov ? resolved.surfaceHoverColor : resolved.surfaceColor;
            ColorRGBA bord = hov ? resolved.accentColor : resolved.borderColor;
            D2DDraw::SliceArc(m_rt.Get(), m_d2dFactory.Get(), hubPt, rIn + (hov ? 2.0f : 0.0f),
                rOut + (hov ? 6.0f : 0.0f), st, sw, topF, botF, bord, resolved.borderWidth, 1.0f);
            float midR = (rIn + rOut) * 0.5f;
            D2D1_POINT_2F ip = { hubPt.x + std::cos(mid) * midR, hubPt.y + std::sin(mid) * midR };
            D2DDraw::ItemIcon(m_rt.Get(), m_dwFactory.Get(), sampleItems[i], ip, 20.0f, resolved.textColor, 1.0f);
        }
        float hubR = resolved.hubRadius * s;
        D2DDraw::GlassCircle(m_rt.Get(), hubPt, hubR, resolved.centerHubColor, resolved.borderColor, resolved.borderWidth, 1.0f);
        m_fontSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        m_fontSmall->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        ComPtr<ID2D1SolidColorBrush> tBr;
        m_rt->CreateSolidColorBrush(resolved.textColor.ToD2D(), &tBr);
        m_rt->DrawTextW(L"WinPie", 6, m_fontSmall.Get(),
            D2D1::RectF(hubPt.x - hubR, hubPt.y - hubR, hubPt.x + hubR, hubPt.y + hubR), tBr.Get());
    }

    m_rt->PopAxisAlignedClip();

    DrawTextLeft(L"LIVE PREVIEW", D2D1::RectF(rc.left + 14.0f, rc.top + 8.0f, rc.left + 130.0f, rc.top + 28.0f),
        m_fontSmall.Get(), resolved.subtextColor);

    D2D1_RECT_F pNodeBtn = D2D1::RectF(rc.right - 178.0f, rc.top + 10.0f, rc.right - 96.0f, rc.top + 34.0f);
    D2D1_RECT_F pPieBtn = D2D1::RectF(rc.right - 90.0f, rc.top + 10.0f, rc.right - 10.0f, rc.top + 34.0f);
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), pNodeBtn, L"Node", pal, !m_previewRadialMode, FluentUI::PtInRectF(m_mouse, pNodeBtn));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), pPieBtn, L"Radial", pal, m_previewRadialMode, FluentUI::PtInRectF(m_mouse, pPieBtn));
    AddHit(pNodeBtn, [this]() { m_previewRadialMode = false; });
    AddHit(pPieBtn, [this]() { m_previewRadialMode = true; });
}

void SettingsUI::RenderStudioTab(const FluentPalette& pal, float x, float y, float w)
{
    PieTheme raw = g_Themes.GetActiveTheme();
    PieTheme resolved = g_Themes.ResolveTheme(raw);
    if (!m_editingThemeName)
    {
        m_themeNameBuffer = raw.name;
    }

    DrawTextLeft(L"Theme Studio", D2D1::RectF(x, y, x + w, y + 36.0f), m_fontH1.Get(), pal.textPrimary);
    y += 46.0f;

    D2D1_RECT_F nameCard = D2D1::RectF(x, y, x + w, y + 68.0f);
    FluentUI::DrawCard(m_rt.Get(), nameCard, pal);
    DrawTextLeft(L"Theme Name", D2D1::RectF(nameCard.left + 16.0f, y + 6.0f, nameCard.left + 140.0f, y + 24.0f),
        m_fontSmall.Get(), pal.textSecondary);

    D2D1_RECT_F inputRc = D2D1::RectF(nameCard.left + 16.0f, y + 26.0f, nameCard.right - 238.0f, y + 58.0f);
    m_themeInputRect = inputRc;

    ComPtr<ID2D1SolidColorBrush> inFill;
    ComPtr<ID2D1SolidColorBrush> inBord;
    m_rt->CreateSolidColorBrush((m_editingThemeName ? pal.controlHover : pal.controlFill).ToD2D(), &inFill);
    m_rt->CreateSolidColorBrush(pal.cardBorder.ToD2D(), &inBord);
    m_rt->FillRoundedRectangle(D2D1::RoundedRect(inputRc, 6.0f, 6.0f), inFill.Get());
    m_rt->DrawRoundedRectangle(D2D1::RoundedRect(inputRc, 6.0f, 6.0f), inBord.Get(), 1.0f);

    if (m_editingThemeName)
    {
        ComPtr<ID2D1SolidColorBrush> accLine;
        m_rt->CreateSolidColorBrush(pal.accent.ToD2D(), &accLine);
        m_rt->FillRoundedRectangle(D2D1::RoundedRect(
            D2D1::RectF(inputRc.left + 2.0f, inputRc.bottom - 2.2f, inputRc.right - 2.0f, inputRc.bottom), 1.0f, 1.0f),
            accLine.Get());
    }

    m_rt->PushAxisAlignedClip(D2D1::RectF(inputRc.left + 6.0f, inputRc.top + 2.0f, inputRc.right - 6.0f, inputRc.bottom - 2.0f),
        D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

    ComPtr<IDWriteTextLayout> layout;
    m_dwFactory->CreateTextLayout(m_themeNameBuffer.c_str(), (UINT32)m_themeNameBuffer.size(),
        m_fontBody.Get(), 4000.0f, inputRc.bottom - inputRc.top, &layout);
    if (layout)
    {
        layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        float textX = inputRc.left + 10.0f;
        float textY = inputRc.top;

        if (m_editingThemeName && m_caretPos != m_selAnchor)
        {
            int a = std::min(m_caretPos, m_selAnchor);
            int b = std::max(m_caretPos, m_selAnchor);
            FLOAT x1 = 0.0f;
            FLOAT y1 = 0.0f;
            FLOAT x2 = 0.0f;
            FLOAT y2 = 0.0f;
            DWRITE_HIT_TEST_METRICS m1 = {};
            DWRITE_HIT_TEST_METRICS m2 = {};
            layout->HitTestTextPosition((UINT32)a, FALSE, &x1, &y1, &m1);
            layout->HitTestTextPosition((UINT32)b, FALSE, &x2, &y2, &m2);
            ComPtr<ID2D1SolidColorBrush> selBr;
            m_rt->CreateSolidColorBrush(pal.accent.ToD2D(0.45f), &selBr);
            m_rt->FillRoundedRectangle(D2D1::RoundedRect(
                D2D1::RectF(textX + x1, inputRc.top + 5.0f, textX + x2, inputRc.bottom - 5.0f), 3.0f, 3.0f),
                selBr.Get());
        }

        ComPtr<ID2D1SolidColorBrush> txtBr;
        m_rt->CreateSolidColorBrush(pal.textPrimary.ToD2D(), &txtBr);
        m_rt->DrawTextLayout({ textX, textY }, layout.Get(), txtBr.Get());

        if (m_editingThemeName)
        {
            FLOAT cx = 0.0f;
            FLOAT cy = 0.0f;
            DWRITE_HIT_TEST_METRICS cm = {};
            layout->HitTestTextPosition((UINT32)m_caretPos, FALSE, &cx, &cy, &cm);
            ComPtr<ID2D1SolidColorBrush> caretBr;
            m_rt->CreateSolidColorBrush(pal.textPrimary.ToD2D(), &caretBr);
            m_rt->DrawLine({ textX + cx, inputRc.top + 6.0f }, { textX + cx, inputRc.bottom - 6.0f }, caretBr.Get(), 1.4f);
        }
    }

    m_rt->PopAxisAlignedClip();

    D2D1_RECT_F btnNew = D2D1::RectF(nameCard.right - 226.0f, y + 20.0f, nameCard.right - 122.0f, y + 54.0f);
    D2D1_RECT_F btnExp = D2D1::RectF(nameCard.right - 114.0f, y + 20.0f, nameCard.right - 14.0f, y + 54.0f);
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnNew, L"+ New Theme", pal, true, FluentUI::PtInRectF(m_mouse, btnNew));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnExp, L"Export JSON", pal, false, FluentUI::PtInRectF(m_mouse, btnExp));

    AddHit(btnNew, [this]()
    {
        g_Themes.CreateCustomTheme(L"My Custom Theme", g_Themes.GetActiveTheme());
        m_themeNameBuffer = g_Themes.GetActiveTheme().name;
        m_editingThemeName = true;
        m_selAnchor = 0;
        m_caretPos = (int)m_themeNameBuffer.size();
        g_Overlay.OnThemeOrSettingsChanged();
    });
    AddHit(btnExp, [this, resolved]()
    {
        std::wstring path;
        if (FluentUI::SaveFileDialog(m_hwnd, L"WinPie Theme (*.json)\0*.json\0", L"json", resolved.id + L".json", path))
        {
            g_Themes.ExportThemeToFile(resolved, path);
        }
    });

    y += 78.0f;

    D2D1_RECT_F prevRc = D2D1::RectF(x, y, x + w, y + 230.0f);
    RenderStudioPreview(pal, resolved, prevRc);
    y += 244.0f;

    D2D1_RECT_F accCard = D2D1::RectF(x, y, x + w, y + 60.0f);
    FluentUI::DrawCard(m_rt.Get(), accCard, pal);
    DrawRowHeader(pal, accCard, L"Follow Windows Accent Color", L"Automatically tint theme with your Windows 11 accent color");
    D2D1_RECT_F accTog = D2D1::RectF(accCard.right - 64.0f, y + 18.0f, accCard.right - 18.0f, y + 42.0f);
    FluentUI::DrawToggle(m_rt.Get(), accTog, raw.followSystemAccent, pal, FluentUI::PtInRectF(m_mouse, accTog));
    AddHit(accTog, [this]()
    {
        PieTheme t = EnsureEditableCustomTheme();
        t.followSystemAccent = !t.followSystemAccent;
        g_Themes.UpdateCustomTheme(t);
        g_Overlay.OnThemeOrSettingsChanged();
    });
    y += 72.0f;

    struct ColorSlot
    {
        const wchar_t* label;
        ColorRGBA current;
        std::function<void(PieTheme&, ColorRGBA)> setter;
    };
    std::vector<ColorSlot> slots = {
        { L"Accent Color",   resolved.accentColor,       [](PieTheme& t, ColorRGBA c) { t.followSystemAccent = false; t.accentColor = c; } },
        { L"Node Surface",   resolved.surfaceColor,      [](PieTheme& t, ColorRGBA c) { t.surfaceColor = c; } },
        { L"Hover Surface",  resolved.surfaceHoverColor, [](PieTheme& t, ColorRGBA c) { t.surfaceHoverColor = c; } },
        { L"Center Hub",     resolved.centerHubColor,    [](PieTheme& t, ColorRGBA c) { t.centerHubColor = c; } },
        { L"Border Color",   resolved.borderColor,       [](PieTheme& t, ColorRGBA c) { t.borderColor = c; } },
        { L"Text Color",     resolved.textColor,         [](PieTheme& t, ColorRGBA c) { t.textColor = c; } },
        { L"Trail Line",     resolved.trailColor,        [](PieTheme& t, ColorRGBA c) { t.trailColor = c; } },
        { L"Wedge Beam",     resolved.wedgeColor,        [](PieTheme& t, ColorRGBA c) { t.wedgeColor = c; } }
    };

    float gap = 12.0f;
    float swCardW = (w - gap) * 0.5f;
    float swCardH = 54.0f;
    for (size_t i = 0; i < slots.size(); ++i)
    {
        int col = (int)(i % 2);
        int row = (int)(i / 2);
        float cx = x + col * (swCardW + gap);
        float cy = y + row * (swCardH + gap);
        D2D1_RECT_F rc = D2D1::RectF(cx, cy, cx + swCardW, cy + swCardH);
        FluentUI::DrawCard(m_rt.Get(), rc, pal);
        DrawTextLeft(slots[i].label, D2D1::RectF(cx + 16.0f, cy, cx + swCardW - 76.0f, cy + swCardH), m_fontBody.Get(), pal.textPrimary);

        D2D1_RECT_F swRc = D2D1::RectF(cx + swCardW - 58.0f, cy + 12.0f, cx + swCardW - 14.0f, cy + 42.0f);
        FluentUI::DrawColorSwatch(m_rt.Get(), swRc, slots[i].current, pal, FluentUI::PtInRectF(m_mouse, swRc));

        auto setter = slots[i].setter;
        ColorRGBA curCol = slots[i].current;
        AddHit(swRc, [this, setter, curCol]()
        {
            ColorRGBA picked = curCol;
            if (FluentUI::PickColorDialog(m_hwnd, picked))
            {
                PieTheme t = EnsureEditableCustomTheme();
                setter(t, picked);
                g_Themes.UpdateCustomTheme(t);
                g_Overlay.OnThemeOrSettingsChanged();
            }
        });
    }
    y += 4 * (swCardH + gap) + 12.0f;

    auto studioSlider = [&](const std::wstring& title, float val, float minV, float maxV, std::function<void(PieTheme&, float)> setter)
    {
        D2D1_RECT_F rc = D2D1::RectF(x, y, x + w, y + 60.0f);
        FluentUI::DrawCard(m_rt.Get(), rc, pal);
        wchar_t valBuf[32] = {};
        swprintf_s(valBuf, L"%.1f", val);
        DrawRowHeader(pal, rc, title, valBuf);
        D2D1_RECT_F tr = D2D1::RectF(rc.right - 200.0f, y + 20.0f, rc.right - 20.0f, y + 40.0f);
        int idx = (int)m_sliders.size();
        FluentUI::DrawSlider(m_rt.Get(), tr, val, minV, maxV, pal, m_draggingSlider == idx);
        AddSlider(tr, minV, maxV, [this, setter](float v)
        {
            PieTheme t = EnsureEditableCustomTheme();
            setter(t, v);
            g_Themes.UpdateCustomTheme(t);
            g_Overlay.OnThemeOrSettingsChanged();
        });
        y += 68.0f;
    };

    studioSlider(L"Glow Intensity", resolved.glowIntensity, 0.0f, 1.5f, [](PieTheme& t, float v) { t.glowIntensity = v; });
    studioSlider(L"Node Radius", resolved.nodeRadius, 22.0f, 48.0f, [](PieTheme& t, float v) { t.nodeRadius = v; });
    studioSlider(L"Ring Radius", resolved.ringRadius, 95.0f, 190.0f, [](PieTheme& t, float v) { t.ringRadius = v; });
    studioSlider(L"Trail Width", resolved.trailWidth, 2.0f, 10.0f, [](PieTheme& t, float v) { t.trailWidth = v; });

    m_maxScrollY = std::max(0.0f, (y + m_scrollY) - m_rt->GetSize().height + 30.0f);
}

void SettingsUI::RenderMenuIconsTab(const FluentPalette& pal, float x, float y, float w)
{
    DrawTextLeft(L"Menu & Windows Icons", D2D1::RectF(x, y, x + w, y + 36.0f), m_fontH1.Get(), pal.textPrimary);
    y += 44.0f;

    D2D1_RECT_F btnUp = D2D1::RectF(x, y, x + 68.0f, y + 34.0f);
    D2D1_RECT_F btnCat = D2D1::RectF(x + 76.0f, y, x + 190.0f, y + 34.0f);
    D2D1_RECT_F btnApp = D2D1::RectF(x + 198.0f, y, x + 302.0f, y + 34.0f);
    D2D1_RECT_F btnDel = D2D1::RectF(x + 310.0f, y, x + 398.0f, y + 34.0f);
    D2D1_RECT_F btnOpen = D2D1::RectF(x + 406.0f, y, x + 516.0f, y + 34.0f);

    bool atRoot = (_wcsicmp(m_browseFolder.c_str(), g_Config.Settings().rootFolder.c_str()) == 0);
    bool hasSelection = (m_selectedItemIdx >= 0 && m_selectedItemIdx < (int)m_browseItems.size());
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnUp, L"Up", pal, false, !atRoot && FluentUI::PtInRectF(m_mouse, btnUp));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnCat, L"+ Category", pal, true, FluentUI::PtInRectF(m_mouse, btnCat));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnApp, L"+ Add App", pal, false, FluentUI::PtInRectF(m_mouse, btnApp));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnDel, L"Delete", pal, false, hasSelection && FluentUI::PtInRectF(m_mouse, btnDel));
    FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), btnOpen, L"Open Folder", pal, false, FluentUI::PtInRectF(m_mouse, btnOpen));

    AddHit(btnUp, [this, atRoot]()
    {
        if (!atRoot)
        {
            fs::path p(m_browseFolder);
            m_browseFolder = p.parent_path().wstring();
            m_selectedItemIdx = -1;
            RefreshMenuBrowser();
        }
    });
    AddHit(btnCat, [this]() { CreateNewCategoryFolder(); });
    AddHit(btnApp, [this]() { AddAppShortcutToCurrentFolder(); });
    AddHit(btnDel, [this]() { DeleteSelectedMenuItem(); });
    AddHit(btnOpen, [this]()
    {
        ShellExecuteW(nullptr, L"open", m_browseFolder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    });

    y += 44.0f;
    DrawTextLeft(L"Folder: " + m_browseFolder, D2D1::RectF(x, y, x + w, y + 22.0f), m_fontSmall.Get(), pal.textSecondary);
    y += 28.0f;

    float itemW = 132.0f;
    float itemH = 74.0f;
    float gap = 10.0f;
    int perRow = std::max(2, (int)((w + gap) / (itemW + gap)));
    for (size_t i = 0; i < m_browseItems.size(); ++i)
    {
        int col = (int)(i % perRow);
        int row = (int)(i / perRow);
        float ix = x + col * (itemW + gap);
        float iy = y + row * (itemH + gap);
        D2D1_RECT_F rc = D2D1::RectF(ix, iy, ix + itemW, iy + itemH);
        bool sel = ((int)i == m_selectedItemIdx);
        bool hover = FluentUI::PtInRectF(m_mouse, rc);

        FluentUI::DrawCard(m_rt.Get(), rc, pal, hover);
        if (sel)
        {
            ComPtr<ID2D1SolidColorBrush> accBr;
            m_rt->CreateSolidColorBrush(pal.accent.ToD2D(), &accBr);
            m_rt->DrawRoundedRectangle(D2D1::RoundedRect(rc, 8.0f, 8.0f), accBr.Get(), 2.0f);
        }

        D2DDraw::ItemIcon(m_rt.Get(), m_dwFactory.Get(), m_browseItems[i], { ix + itemW * 0.5f, iy + 28.0f }, 30.0f, pal.textPrimary, 1.0f);
        m_fontSmall->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        m_fontSmall->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        ComPtr<ID2D1SolidColorBrush> tBr;
        m_rt->CreateSolidColorBrush(pal.textPrimary.ToD2D(), &tBr);
        m_rt->DrawTextW(m_browseItems[i].label.c_str(), (UINT32)m_browseItems[i].label.size(),
            m_fontSmall.Get(), D2D1::RectF(ix + 6.0f, iy + 48.0f, ix + itemW - 6.0f, iy + itemH - 4.0f), tBr.Get());

        int idx = (int)i;
        AddHit(rc, [this, idx]()
        {
            if (m_selectedItemIdx == idx && m_browseItems[idx].isCategory)
            {
                m_browseFolder = m_browseItems[idx].path;
                m_selectedItemIdx = -1;
                RefreshMenuBrowser();
            }
            else
            {
                m_selectedItemIdx = idx;
            }
        });
    }

    int itemRows = std::max(1, (int)((m_browseItems.size() + perRow - 1) / perRow));
    y += itemRows * (itemH + gap) + 18.0f;

    if (m_selectedItemIdx >= 0 && m_selectedItemIdx < (int)m_browseItems.size())
    {
        const PieItem& selItem = m_browseItems[m_selectedItemIdx];
        std::wstring hint = selItem.isCategory ? L" (click folder tile again to enter)" : L"";
        DrawTextLeft(L"Choose Icon for: " + selItem.label + hint, D2D1::RectF(x, y, x + w, y + 26.0f), m_fontH2.Get(), pal.textPrimary);
        y += 34.0f;

        D2D1_RECT_F tWin = D2D1::RectF(x, y, x + 138.0f, y + 32.0f);
        D2D1_RECT_F tFlu = D2D1::RectF(x + 146.0f, y, x + 284.0f, y + 32.0f);
        D2D1_RECT_F tFil = D2D1::RectF(x + 292.0f, y, x + 422.0f, y + 32.0f);
        D2D1_RECT_F tRst = D2D1::RectF(x + 430.0f, y, x + 530.0f, y + 32.0f);

        FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), tWin, L"Windows Icons", pal, m_iconPickerTab == 0, FluentUI::PtInRectF(m_mouse, tWin));
        FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), tFlu, L"Fluent Icons", pal, m_iconPickerTab == 1, FluentUI::PtInRectF(m_mouse, tFlu));
        FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), tFil, L"Custom File...", pal, false, FluentUI::PtInRectF(m_mouse, tFil));
        FluentUI::DrawButton(m_rt.Get(), m_fontSmall.Get(), tRst, L"Auto Icon", pal, false, FluentUI::PtInRectF(m_mouse, tRst));

        std::wstring selPath = selItem.path;
        AddHit(tWin, [this]() { m_iconPickerTab = 0; });
        AddHit(tFlu, [this]() { m_iconPickerTab = 1; });
        AddHit(tFil, [this, selPath]()
        {
            std::wstring f;
            if (FluentUI::OpenFileDialog(m_hwnd, L"Icons & Images (*.ico;*.png;*.exe)\0*.ico;*.png;*.exe\0All Files\0*.*\0", f))
            {
                g_Config.SetIconForPath(selPath, { IconKind::CustomFile, f, 0 });
                RefreshMenuBrowser();
                g_Overlay.OnThemeOrSettingsChanged();
            }
        });
        AddHit(tRst, [this, selPath]()
        {
            g_Config.ClearIconForPath(selPath);
            RefreshMenuBrowser();
            g_Overlay.OnThemeOrSettingsChanged();
        });

        y += 44.0f;

        const auto& catalog = (m_iconPickerTab == 0) ? IconManager::GetWindowsSystemIcons() : IconManager::GetFluentGlyphIcons();
        float tileSz = 54.0f;
        float tileGap = 8.0f;
        int cols = std::max(4, (int)((w + tileGap) / (tileSz + tileGap)));

        for (size_t i = 0; i < catalog.size(); ++i)
        {
            int col = (int)(i % cols);
            int row = (int)(i / cols);
            float tx = x + col * (tileSz + tileGap);
            float ty = y + row * (tileSz + tileGap);
            D2D1_RECT_F rc = D2D1::RectF(tx, ty, tx + tileSz, ty + tileSz);
            bool hover = FluentUI::PtInRectF(m_mouse, rc);

            FluentUI::DrawCard(m_rt.Get(), rc, pal, hover);
            PieItem preview = { catalog[i].name, L"", false, catalog[i].ref };
            D2DDraw::ItemIcon(m_rt.Get(), m_dwFactory.Get(), preview, { tx + tileSz * 0.5f, ty + tileSz * 0.5f }, 28.0f, pal.textPrimary, 1.0f);

            IconRef pickedRef = catalog[i].ref;
            AddHit(rc, [this, selPath, pickedRef]()
            {
                g_Config.SetIconForPath(selPath, pickedRef);
                RefreshMenuBrowser();
                g_Overlay.OnThemeOrSettingsChanged();
            });
        }

        int iconRows = (int)((catalog.size() + cols - 1) / cols);
        y += iconRows * (tileSz + tileGap) + 32.0f;
    }

    m_maxScrollY = std::max(0.0f, (y + m_scrollY) - m_rt->GetSize().height + 30.0f);
}
