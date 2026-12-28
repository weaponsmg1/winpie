#pragma once

#include "windows.h"

class WinPieApp
{
public:
    WinPieApp();

    int Run(HINSTANCE hInst);
    void ReRegisterHotkey();
    void UnregisterHotkey();

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void CreateOverlayWindow();

    HINSTANCE m_hInst = nullptr;
    HWND m_hwnd = nullptr;
};

extern WinPieApp g_App;
