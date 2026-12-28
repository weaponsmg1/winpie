#pragma once

#include "windows.h"
#include "shellapi.h"

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAYMENU_SHOW 1001
#define ID_TRAYMENU_SETTINGS 1002
#define ID_TRAYMENU_OPENFOLDER 1003
#define ID_TRAYMENU_AUTOSTART 1004
#define ID_TRAYMENU_EXIT 1005

class TrayManager
{
public:
    TrayManager();
    ~TrayManager();

    void Initialize(HINSTANCE hInst, HWND hwnd);
    void Shutdown();
    void ShowMenu();
    void ToggleStartup(bool showMessageBox = true);
    bool IsInStartup() const;

private:
    HWND m_hwnd = nullptr;
    NOTIFYICONDATAW m_nid = {};
    bool m_created = false;
};

extern TrayManager g_Tray;
