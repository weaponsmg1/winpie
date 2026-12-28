#include "TrayManager.h"
#include "ConfigManager.h"
#include "shlobj.h"
#include "filesystem"

namespace fs = std::filesystem;

TrayManager g_Tray;

TrayManager::TrayManager()
{
}

TrayManager::~TrayManager()
{
    Shutdown();
}

void TrayManager::Initialize(HINSTANCE hInst, HWND hwnd)
{
    m_hwnd = hwnd;
    m_nid = {};
    m_nid.cbSize = sizeof(m_nid);
    m_nid.hWnd = m_hwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = LoadIconW(hInst, L"IDI_APP");
    if (!m_nid.hIcon)
    {
        m_nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    }
    wcscpy_s(m_nid.szTip, L"WinPie");
    Shell_NotifyIconW(NIM_ADD, &m_nid);
    m_created = true;
}

void TrayManager::Shutdown()
{
    if (m_created)
    {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_created = false;
    }
}

bool TrayManager::IsInStartup() const
{
    wchar_t path[MAX_PATH] = {};
    SHGetFolderPathW(nullptr, CSIDL_STARTUP, nullptr, 0, path);
    fs::path lnk = fs::path(path) / L"WinPie.lnk";
    std::error_code ec;
    return fs::exists(lnk, ec);
}

void TrayManager::ToggleStartup(bool showMessageBox)
{
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    wchar_t startup[MAX_PATH] = {};
    SHGetFolderPathW(nullptr, CSIDL_STARTUP, nullptr, 0, startup);
    fs::path lnk = fs::path(startup) / L"WinPie.lnk";
    std::error_code ec;
    if (fs::exists(lnk, ec))
    {
        fs::remove(lnk, ec);
        if (showMessageBox)
        {
            MessageBoxW(nullptr, L"Removed from startup", L"WinPie", MB_OK);
        }
    }
    else
    {
        IShellLinkW* sl = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&sl))))
        {
            sl->SetPath(exe);
            sl->SetDescription(L"WinPie Launcher");
            IPersistFile* pf = nullptr;
            if (SUCCEEDED(sl->QueryInterface(IID_PPV_ARGS(&pf))))
            {
                pf->Save(lnk.c_str(), TRUE);
                pf->Release();
            }
            sl->Release();
        }
        if (showMessageBox)
        {
            MessageBoxW(nullptr, L"Added to startup", L"WinPie", MB_OK);
        }
    }
}

void TrayManager::ShowMenu()
{
    HMENU h = CreatePopupMenu();
    std::wstring hk = ConfigManager::FormatHotkey(g_Config.Settings().hotkeyModifiers, g_Config.Settings().hotkeyVk);
    std::wstring showLbl = L"Show Menu (" + hk + L")";
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_SHOW, showLbl.c_str());
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_SETTINGS, L"Settings...");
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_OPENFOLDER, L"Open Menu Folder");
    AppendMenuW(h, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_AUTOSTART, IsInStartup() ? L"Remove from Startup" : L"Add to Startup");
    AppendMenuW(h, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(h, MF_STRING, ID_TRAYMENU_EXIT, L"Exit");

    POINT pt = {};
    GetCursorPos(&pt);
    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(h, TPM_RIGHTBUTTON, pt.x, pt.y, 0, m_hwnd, nullptr);
    DestroyMenu(h);
}
