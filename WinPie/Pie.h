#pragma once
#define _USE_MATH_DEFINES
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <filesystem>

using namespace Gdiplus;
namespace fs = std::filesystem;

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAYMENU_SHOW 1001
#define ID_TRAYMENU_AUTOSTART 1002
#define ID_TRAYMENU_EXIT 1003

struct PieItem
{
    std::wstring label;
    std::wstring path;
    bool isCategory;
};

class PieRenderer
{
public:
    PieRenderer(HWND hwnd);
    ~PieRenderer();

    void LoadCategories();
    void LoadPrograms(const std::wstring& folder);
    void ShowPie(bool on);
    void Redraw();
    void UpdateAnim();
    void OnMouseMove(POINT pt);
    void OnClick(POINT pt);
    bool IsVisible() const { return m_visible; }
    bool IsAnimating() const { return m_animShow; }
    void Hide();

private:
    void EnsureBitmap(int w, int h);
    void DrawFrame(Gdiplus::Graphics& g, const std::vector<PieItem>& items, double scale, double opa);
    void DrawSlice(Gdiplus::Graphics& g, float cx, float cy, float rInner, float rOuter,
        float startRad, float sweepRad, bool hover, const std::wstring& label, REAL labelSize);
    int HitTestSlice(POINT pt, double scale, int count);
    void CenterOnPrimary();
    void LaunchFile(const std::wstring& path);

private:
    HWND m_hwnd;
    bool m_visible;
    bool m_inSubMenu;
    std::vector<PieItem> m_items;
    std::vector<PieItem> m_subItems;
    std::wstring m_currentCategory;
    double m_animScale;
    double m_animOpa;
    bool m_animShow;
    int m_hoverIndex;
    HBITMAP m_hBmp;
    SIZE m_bmpSize;
    POINT m_center;
    int m_monitorW;
    int m_monitorH;
};

class TrayIcon
{
public:
    TrayIcon(HWND hwnd);
    ~TrayIcon();

    void ShowMenu();
    void ToggleStartup();
    bool IsInStartup() const;
    bool IsAutoStart() const { return m_autoStart; }

private:
    void CreateTray();
    void RemoveTray();

private:
    HWND m_hwnd;
    NOTIFYICONDATA m_nid{};
    bool m_autoStart;
};

class WinPieApp
{
public:
    WinPieApp(HINSTANCE hInst);
    int Run();

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void RegisterHotkey();
    void CreateMainWindow();

private:
    HINSTANCE m_hInst;
    HWND m_hWnd;
    ULONG_PTR m_gdiplusToken;
    PieRenderer* m_renderer;
    TrayIcon* m_tray;
};
