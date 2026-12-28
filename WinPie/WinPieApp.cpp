#include "WinPieApp.h"
#include "ConfigManager.h"
#include "IconManager.h"
#include "OverlayMenu.h"
#include "SettingsUI.h"
#include "TrayManager.h"
#include "D2DDevice.h"
#include "windowsx.h"
#include "mmsystem.h"
#include "dwmapi.h"

WinPieApp g_App;

namespace
{
    constexpr int kHotkeyId = 100;
    constexpr UINT_PTR kAnimTimerId = 1;
}

WinPieApp::WinPieApp()
{
}

int WinPieApp::Run(HINSTANCE hInst)
{
    m_hInst = hInst;
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32)
    {
        typedef BOOL(WINAPI* SetDpiCtxFn)(DPI_AWARENESS_CONTEXT);
        SetDpiCtxFn fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(hUser32, "SetProcessDpiAwarenessContext"));
        if (fn)
        {
            fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        }
        else
        {
            SetProcessDPIAware();
        }
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    g_Config.LoadAll();
    g_Icons.Initialize();

    CreateOverlayWindow();
    g_Overlay.Initialize(m_hwnd);
    g_Settings.Initialize(m_hInst);
    g_Tray.Initialize(m_hInst, m_hwnd);
    ReRegisterHotkey();

    ShowWindow(m_hwnd, SW_HIDE);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    UnregisterHotKey(m_hwnd, kHotkeyId);
    g_Tray.Shutdown();
    g_D2D.Shutdown();
    g_Icons.ClearAllCaches();
    CoUninitialize();
    return 0;
}

void WinPieApp::ReRegisterHotkey()
{
    if (!m_hwnd)
    {
        return;
    }
    UnregisterHotKey(m_hwnd, kHotkeyId);
    RegisterHotKey(m_hwnd, kHotkeyId, g_Config.Settings().hotkeyModifiers, g_Config.Settings().hotkeyVk);
}

void WinPieApp::UnregisterHotkey()
{
    if (!m_hwnd)
    {
        return;
    }
    UnregisterHotKey(m_hwnd, kHotkeyId);
}

void WinPieApp::CreateOverlayWindow()
{
    WNDCLASSW wc = {};
    wc.hInstance = m_hInst;
    wc.lpszClassName = L"WinPieOverlayWnd";
    wc.lpfnWndProc = WndProc;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    m_hwnd = CreateWindowExW(
        WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"WinPieOverlayWnd", L"WinPie", WS_POPUP,
        0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr, m_hInst, this);
}

LRESULT CALLBACK WinPieApp::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_CREATE)
    {
        timeBeginPeriod(1);
        SetTimer(hWnd, kAnimTimerId, 8, nullptr);
        return 0;
    }
    return g_App.HandleMessage(hWnd, msg, wParam, lParam);
}

LRESULT WinPieApp::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_TIMER:
        if (wParam == kAnimTimerId && g_Overlay.IsVisible())
        {
            g_Overlay.TickAndRender();
        }
        return 0;
    case WM_HOTKEY:
        if (wParam == kHotkeyId)
        {
            g_Overlay.Toggle();
        }
        return 0;
    case WM_MOUSEMOVE:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        g_Overlay.OnMouseMove(pt);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        g_Overlay.OnLeftClick(pt);
        return 0;
    }
    case WM_RBUTTONDOWN:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        g_Overlay.OnRightClick(pt);
        return 0;
    }
    case WM_KEYDOWN:
        g_Overlay.OnKeyDown(wParam);
        return 0;
    case WM_DWMCOLORIZATIONCOLORCHANGED:
    case WM_SETTINGCHANGE:
        g_Overlay.OnThemeOrSettingsChanged();
        g_Settings.OnSystemThemeChanged();
        return 0;
    case WM_TRAYICON:
        if (lParam == WM_RBUTTONUP)
        {
            g_Tray.ShowMenu();
        }
        else if (lParam == WM_LBUTTONDBLCLK)
        {
            g_Settings.Open();
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case ID_TRAYMENU_SHOW:
            g_Overlay.Show();
            break;
        case ID_TRAYMENU_SETTINGS:
            g_Settings.Open();
            break;
        case ID_TRAYMENU_OPENFOLDER:
            ShellExecuteW(nullptr, L"open", g_Config.Settings().rootFolder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case ID_TRAYMENU_AUTOSTART:
            g_Tray.ToggleStartup(true);
            break;
        case ID_TRAYMENU_EXIT:
            PostQuitMessage(0);
            break;
        }
        return 0;
    case WM_DESTROY:
        KillTimer(hWnd, kAnimTimerId);
        timeEndPeriod(1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
