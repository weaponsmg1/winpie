#include "Pie.h"
#include <windowsx.h>


static const float RADIUS_OUTER = 220.0f;
static const float RADIUS_INNER = 74.0f;
static const float CENTER_GLOW = 62.0f;
static const float LABEL_RADIUS = 150.0f;
static const float BG_DIM_ALPHA = 140.0f;

static Color ColorFromARGB(BYTE a, BYTE r, BYTE g, BYTE b)
{
    return Color(a, r, g, b);
}

static HBITMAP CreateDIB32(int w, int h, void** ppvBits)
{
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* pv = nullptr;
    HBITMAP hbmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &pv, nullptr, 0);
    if (ppvBits) *ppvBits = pv;
    return hbmp;
}

static Color GetAccentColor()
{
    DWORD color = 0;
    DWORD size = sizeof(color);
    if (RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\DWM",
        L"AccentColor",
        RRF_RT_REG_DWORD, nullptr, &color, &size) == ERROR_SUCCESS)
    {
        BYTE r = (BYTE)((color >> 0) & 0xFF);
        BYTE g = (BYTE)((color >> 8) & 0xFF);
        BYTE b = (BYTE)((color >> 16) & 0xFF);
        return Color(220, r, g, b);
    }
    return Color(200, 60, 140, 255);
}


PieRenderer::PieRenderer(HWND hwnd)
    : m_hwnd(hwnd), m_visible(false), m_inSubMenu(false),
    m_animScale(0.0), m_animOpa(0.0), m_animShow(false),
    m_hoverIndex(-1), m_hBmp(nullptr), m_monitorW(0), m_monitorH(0)
{
    m_bmpSize = { 0, 0 };
    m_center = { 0, 0 };
    LoadCategories();
}

PieRenderer::~PieRenderer()
{
    if (m_hBmp) DeleteObject(m_hBmp);
}

void PieRenderer::CenterOnPrimary()
{
    m_monitorW = GetSystemMetrics(SM_CXSCREEN);
    m_monitorH = GetSystemMetrics(SM_CYSCREEN);
    m_center.x = m_monitorW / 2;
    m_center.y = m_monitorH / 2;
}

void PieRenderer::EnsureBitmap(int w, int h)
{
    if (m_hBmp && (m_bmpSize.cx == w && m_bmpSize.cy == h)) return;
    if (m_hBmp) { DeleteObject(m_hBmp); m_hBmp = nullptr; }
    m_bmpSize = { w, h };
    m_hBmp = CreateDIB32(w, h, nullptr);
}

void PieRenderer::DrawSlice(Graphics& g, float cx, float cy, float rInner, float rOuter,
    float startRad, float sweepRad, bool hover,
    const std::wstring& label, REAL labelSize)
{
    Color colBase = GetAccentColor();
    Color colHover = ColorFromARGB(220, 255, 170, 60);
    LinearGradientBrush lgb(RectF(cx - rOuter, cy - rOuter, rOuter * 2, rOuter * 2),
        hover ? colHover : colBase,
        hover ? ColorFromARGB(160, 255, 110, 30) : ColorFromARGB(160, 40, 90, 200),
        45.0f);
    GraphicsPath path;
    path.AddArc(cx - rOuter, cy - rOuter, rOuter * 2, rOuter * 2,
        startRad * 180.0f / (float)M_PI, sweepRad * 180.0f / (float)M_PI);
    path.AddArc(cx - rInner, cy - rInner, rInner * 2, rInner * 2,
        (startRad + sweepRad) * 180.0f / (float)M_PI, -sweepRad * 180.0f / (float)M_PI);
    path.CloseFigure();
    g.FillPath(&lgb, &path);
    Pen pen(ColorFromARGB(180, 255, 255, 255), hover ? 3.0f : 1.5f);
    g.DrawPath(&pen, &path);
    if (!label.empty())
    {
        float mid = startRad + sweepRad / 2.0f;
        PointF p(cx + LABEL_RADIUS * cosf(mid), cy + LABEL_RADIUS * sinf(mid));
        StringFormat sf;
        sf.SetAlignment(StringAlignmentCenter);
        sf.SetLineAlignment(StringAlignmentCenter);
        FontFamily ff(L"Segoe UI");
        Font font(&ff, labelSize, FontStyleBold, UnitPixel);
        SolidBrush tb(ColorFromARGB(230, 255, 255, 255));
        g.DrawString(label.c_str(), -1, &font, p, &sf, &tb);
    }
}

void PieRenderer::DrawFrame(Graphics& g, const std::vector<PieItem>& items, double scale, double opa)
{
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    float fopa = (float)opa;
    SolidBrush dim(ColorFromARGB((BYTE)(BG_DIM_ALPHA * fopa), 10, 10, 16));
    g.FillRectangle(&dim, 0, 0, m_bmpSize.cx, m_bmpSize.cy);
    float cx = (float)m_center.x, cy = (float)m_center.y;
    float rOuter = (float)(RADIUS_OUTER * scale), rInner = (float)(RADIUS_INNER * scale);
    GraphicsPath gp;
    gp.AddEllipse(cx - CENTER_GLOW, cy - CENTER_GLOW, CENTER_GLOW * 2, CENTER_GLOW * 2);
    PathGradientBrush glow(&gp);
    glow.SetCenterPoint(PointF(cx, cy));
    Color cC = ColorFromARGB((BYTE)(200 * fopa), 255, 255, 255);
    Color eC = ColorFromARGB(0, 255, 255, 255);
    glow.SetCenterColor(cC);
    INT count = 1;
    glow.SetSurroundColors(&eC, &count);
    g.FillPath(&glow, &gp);
    const float slice = (float)((2.0 * M_PI) / items.size());
    for (size_t i = 0; i < items.size(); ++i)
    {
        float start = (float)(-M_PI / 2 + i * slice);
        bool hover = (i == (size_t)m_hoverIndex);
        DrawSlice(g, cx, cy, rInner, rOuter, start, slice - 0.04f, hover,
            items[i].label, hover ? 18.0f : 16.0f);
    }
    Pen ring(ColorFromARGB((BYTE)(220 * fopa), 255, 255, 255), 2.0f);
    g.DrawEllipse(&ring, cx - rInner, cy - rInner, rInner * 2, rInner * 2);
}

void PieRenderer::LoadCategories()
{
    m_items.clear();
    fs::path base = L"C:\\WinPie";
    if (!fs::exists(base)) fs::create_directories(base);
    for (auto& p : fs::directory_iterator(base))
    {
        if (p.is_directory())
            m_items.push_back({ p.path().filename().wstring(), p.path().wstring(), true });
    }
    if (m_items.empty()) m_items.push_back({ L"(Empty)", L"", false });
}

void PieRenderer::LoadPrograms(const std::wstring& folder)
{
    m_subItems.clear();
    for (auto& p : fs::directory_iterator(folder))
    {
        if (p.path().extension() == L".exe" || p.path().extension() == L".lnk")
            m_subItems.push_back({ p.path().filename().stem().wstring(), p.path().wstring(), false });
    }
    if (m_subItems.empty()) m_subItems.push_back({ L"(Empty)", L"", false });
}

void PieRenderer::LaunchFile(const std::wstring& path)
{
    ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void PieRenderer::ShowPie(bool on)
{
    if (on)
    {
        CenterOnPrimary();
        m_animShow = true;
        m_animScale = 0.5;
        m_animOpa = 0.0;
        m_visible = true;
        m_inSubMenu = false;      
        m_currentCategory.clear(); 
        LoadCategories();           
        ShowWindow(m_hwnd, SW_SHOW);
        UpdateWindow(m_hwnd);
        Redraw();
    }
    else m_animShow = false;
}


void PieRenderer::Hide()
{
    m_animShow = false;
}

void PieRenderer::Redraw()
{
    if (!m_visible) return;
    EnsureBitmap(m_monitorW, m_monitorH);
    HDC sdc = GetDC(nullptr);
    HDC mdc = CreateCompatibleDC(sdc);
    HBITMAP old = (HBITMAP)SelectObject(mdc, m_hBmp);
    Graphics g(mdc);
    g.Clear(Color(0, 0, 0, 0));
    DrawFrame(g, m_inSubMenu ? m_subItems : m_items, m_animScale, m_animOpa);
    POINT src{ 0,0 }, dst{ 0,0 };
    BLENDFUNCTION bf{};
    bf.BlendOp = AC_SRC_OVER;
    bf.SourceConstantAlpha = 255;
    bf.AlphaFormat = AC_SRC_ALPHA;
    SIZE sz{ m_bmpSize.cx, m_bmpSize.cy };
    UpdateLayeredWindow(m_hwnd, sdc, &dst, &sz, mdc, &src, 0, &bf, ULW_ALPHA);
    SelectObject(mdc, old);
    DeleteDC(mdc);
    ReleaseDC(nullptr, sdc);
}

int PieRenderer::HitTestSlice(POINT pt, double scale, int count)
{
    float cx = (float)m_center.x, cy = (float)m_center.y;
    float dx = pt.x - cx, dy = pt.y - cy;
    float r2 = dx * dx + dy * dy;
    float rI = (float)(RADIUS_INNER * scale), rO = (float)(RADIUS_OUTER * scale);
    if (r2 < rI * rI || r2 > rO * rO) return -1;
    float ang = (float)atan2(dy, dx);
    ang -= (float)(-M_PI / 2);
    if (ang < 0) ang += (float)(2 * M_PI);
    int idx = (int)floor(ang / ((float)(2 * M_PI) / count));
    if (idx < 0 || idx >= count) return -1;
    return idx;
}

void PieRenderer::OnMouseMove(POINT pt)
{
    if (!m_visible) return;
    int idx = HitTestSlice(pt, m_animScale, (int)(m_inSubMenu ? m_subItems.size() : m_items.size()));
    if (idx != m_hoverIndex)
    {
        m_hoverIndex = idx;
        Redraw();
    }
}

void PieRenderer::OnClick(POINT pt)
{
    if (!m_visible) return;
    int idx = HitTestSlice(pt, m_animScale, (int)(m_inSubMenu ? m_subItems.size() : m_items.size()));
    if (m_inSubMenu)
    {
        if (idx >= 0 && idx < (int)m_subItems.size() && !m_subItems[idx].path.empty())
            LaunchFile(m_subItems[idx].path);
        Hide();
    }
    else
    {
        if (idx >= 0 && idx < (int)m_items.size() && m_items[idx].isCategory)
        {
            m_currentCategory = m_items[idx].path;
            LoadPrograms(m_currentCategory);
            m_inSubMenu = true;
            m_hoverIndex = -1;
            Redraw();
        }
        else Hide();
    }
}

void PieRenderer::UpdateAnim()
{
    static double speed = 0.1;
    if (m_visible)
    {
        if (m_animShow)
        {
            m_animScale += (1.0 - m_animScale) * speed;
            m_animOpa += (1.0 - m_animOpa) * speed;
            if (m_animScale > 0.999) m_animScale = 1.0;
            if (m_animOpa > 0.999) m_animOpa = 1.0;
        }
        else
        {
            m_animScale += (0.0 - m_animScale) * speed * 1.5;
            m_animOpa += (0.0 - m_animOpa) * speed * 1.5;
            if (m_animOpa < 0.02)
            {
                m_animOpa = 0.0;
                m_visible = false;
                ShowWindow(m_hwnd, SW_HIDE);
            }
        }
    }
}


TrayIcon::TrayIcon(HWND hwnd)
    : m_hwnd(hwnd), m_autoStart(false)
{
    m_nid = {};
    CreateTray();
    m_autoStart = IsInStartup();
}

TrayIcon::~TrayIcon()
{
    RemoveTray();
}

void TrayIcon::CreateTray()
{
    m_nid.cbSize = sizeof(m_nid);
    m_nid.hWnd = m_hwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcscpy_s(m_nid.szTip, L"WinPie");
    Shell_NotifyIcon(NIM_ADD, &m_nid);
}

void TrayIcon::RemoveTray()
{
    Shell_NotifyIcon(NIM_DELETE, &m_nid);
}

bool TrayIcon::IsInStartup() const
{
    wchar_t path[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_STARTUP, nullptr, 0, path);
    fs::path lnk = fs::path(path) / L"WinPie.lnk";
    return fs::exists(lnk);
}

void TrayIcon::ToggleStartup()
{
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    wchar_t startup[MAX_PATH];
    SHGetFolderPathW(nullptr, CSIDL_STARTUP, nullptr, 0, startup);
    fs::path lnk = fs::path(startup) / L"WinPie.lnk";
    if (fs::exists(lnk))
    {
        fs::remove(lnk);
        m_autoStart = false;
        MessageBoxW(nullptr, L"Removed from startup", L"WinPie", MB_OK);
    }
    else
    {
        IShellLinkW* sl;
        IPersistFile* pf;
        CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sl));
        sl->SetPath(exe);
        sl->SetDescription(L"WinPie Launcher");
        sl->QueryInterface(IID_PPV_ARGS(&pf));
        pf->Save(lnk.c_str(), TRUE);
        pf->Release();
        sl->Release();
        m_autoStart = true;
        MessageBoxW(nullptr, L"Added to startup", L"WinPie", MB_OK);
    }
}

void TrayIcon::ShowMenu()
{
    HMENU h = CreatePopupMenu();
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_SHOW, L"Show Menu (Alt+Space)");
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_AUTOSTART, m_autoStart ? L"Remove from Startup" : L"Add to Startup");
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_EXIT, L"Exit");
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(h, TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hwnd, nullptr);
    DestroyMenu(h);
}


WinPieApp::WinPieApp(HINSTANCE hInst)
    : m_hInst(hInst), m_hWnd(nullptr), m_gdiplusToken(0),
    m_renderer(nullptr), m_tray(nullptr)
{
}

int WinPieApp::Run()
{
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    GdiplusStartupInput gpsi;
    GdiplusStartup(&m_gdiplusToken, &gpsi, nullptr);
    CreateMainWindow();
    m_renderer = new PieRenderer(m_hWnd);
    m_tray = new TrayIcon(m_hWnd);
    RegisterHotkey();
    ShowWindow(m_hWnd, SW_HIDE);
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    delete m_renderer;
    delete m_tray;
    GdiplusShutdown(m_gdiplusToken);
    CoUninitialize();
    return 0;
}

void WinPieApp::RegisterHotkey()
{
    RegisterHotKey(m_hWnd, 100, MOD_ALT, VK_SPACE);
}

void WinPieApp::CreateMainWindow()
{
    WNDCLASSW wc{};
    wc.hInstance = m_hInst;
    wc.lpszClassName = L"PieWnd";
    wc.lpfnWndProc = WndProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    m_hWnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"PieWnd", L"PieOverlay", WS_POPUP, 0, 0,
        GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr, m_hInst, this);
}

LRESULT CALLBACK WinPieApp::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    WinPieApp* app = reinterpret_cast<WinPieApp*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    if (msg == WM_CREATE)
    {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        app = reinterpret_cast<WinPieApp*>(cs->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)app);
        timeBeginPeriod(1);
        SetTimer(hWnd, 1, 4, nullptr);
        return 0;
    }
    if (!app || !app->m_renderer) return DefWindowProc(hWnd, msg, wParam, lParam);

    switch (msg)
    {
    case WM_TIMER:
        if (wParam == 1 && app->m_renderer->IsVisible())
        {
            app->m_renderer->UpdateAnim();
            app->m_renderer->Redraw();
        }
        return 0;
    case WM_HOTKEY:
        if (wParam == 100)
        {
            app->m_renderer->LoadCategories();
            app->m_renderer->ShowPie(!app->m_renderer->IsVisible() || !app->m_renderer->IsAnimating());
        }
        return 0;
    case WM_MOUSEMOVE:
    {
        POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        app->m_renderer->OnMouseMove(pt);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        app->m_renderer->OnClick(pt);
        return 0;
    }
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE)
        {
            app->m_renderer->Hide();
            return 0;
        }
        return 0;
    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP) app->m_tray->ShowMenu();
        else if (lParam == WM_LBUTTONDBLCLK)
        {
            app->m_renderer->LoadCategories();
            app->m_renderer->ShowPie(true);
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case ID_TRAYMENU_SHOW:
            app->m_renderer->LoadCategories();
            app->m_renderer->ShowPie(true);
            break;
        case ID_TRAYMENU_AUTOSTART:
            app->m_tray->ToggleStartup();
            break;
        case ID_TRAYMENU_EXIT:
            PostQuitMessage(0);
            break;
        }
        return 0;
    case WM_DESTROY:
        timeEndPeriod(1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}
