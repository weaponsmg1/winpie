#pragma once

#include "windows.h"
#include "d3d11.h"
#include "dxgi1_2.h"
#include "d2d1_1.h"
#include "dwrite.h"
#include "dcomp.h"
#include "wrl/client.h"

using Microsoft::WRL::ComPtr;

class D2DDevice
{
public:
    D2DDevice();
    ~D2DDevice();

    bool Initialize(HWND hwnd);
    bool EnsureSwapChain(int width, int height);
    bool RecreateDeviceResources();
    void Shutdown();

    ID2D1Factory1* Factory() const;
    ID2D1DeviceContext* Context() const;
    IDWriteFactory* DWrite() const;
    IDWriteTextFormat* FontTitle() const;
    IDWriteTextFormat* FontSubtitle() const;
    IDWriteTextFormat* FontLabel() const;

    bool BeginFrame();
    bool EndFrameAndPresent();

    int Width() const;
    int Height() const;

private:
    bool CreateDeviceResources();
    void DiscardDeviceResources();

    HWND m_hwnd = nullptr;
    int m_width = 0;
    int m_height = 0;

    ComPtr<ID3D11Device> m_d3dDevice;
    ComPtr<IDXGIDevice> m_dxgiDevice;
    ComPtr<IDXGISwapChain1> m_swapChain;
    ComPtr<ID2D1Factory1> m_d2dFactory;
    ComPtr<ID2D1Device> m_d2dDevice;
    ComPtr<ID2D1DeviceContext> m_d2dContext;
    ComPtr<ID2D1Bitmap1> m_targetBitmap;
    ComPtr<IDCompositionDevice> m_dcompDevice;
    ComPtr<IDCompositionTarget> m_dcompTarget;
    ComPtr<IDCompositionVisual> m_dcompVisual;
    ComPtr<IDWriteFactory> m_dwriteFactory;
    ComPtr<IDWriteTextFormat> m_fontTitle;
    ComPtr<IDWriteTextFormat> m_fontSubtitle;
    ComPtr<IDWriteTextFormat> m_fontLabel;
};

extern D2DDevice g_D2D;
