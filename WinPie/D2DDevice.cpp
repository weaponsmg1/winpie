#include "D2DDevice.h"
#include "IconManager.h"

D2DDevice g_D2D;

D2DDevice::D2DDevice()
{
}

D2DDevice::~D2DDevice()
{
    Shutdown();
}

bool D2DDevice::Initialize(HWND hwnd)
{
    m_hwnd = hwnd;
    D2D1_FACTORY_OPTIONS opts = {};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &opts, &m_d2dFactory)))
    {
        return false;
    }

    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &m_dwriteFactory)))
    {
        return false;
    }

    const wchar_t* uiFont = WinSystemInfo::GetUiFontName();
    m_dwriteFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_SEMI_BOLD,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14.5f, L"en-us", &m_fontTitle);
    m_fontTitle->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_fontTitle->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    m_fontTitle->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);

    m_dwriteFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_REGULAR,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 11.5f, L"en-us", &m_fontSubtitle);
    m_fontSubtitle->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_fontSubtitle->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    m_dwriteFactory->CreateTextFormat(uiFont, nullptr, DWRITE_FONT_WEIGHT_MEDIUM,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 13.0f, L"en-us", &m_fontLabel);
    m_fontLabel->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_fontLabel->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

    return CreateDeviceResources();
}

bool D2DDevice::CreateDeviceResources()
{
    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        levels, _countof(levels), D3D11_SDK_VERSION, &m_d3dDevice, nullptr, nullptr);
    if (FAILED(hr))
    {
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags,
            levels, _countof(levels), D3D11_SDK_VERSION, &m_d3dDevice, nullptr, nullptr);
    }
    if (FAILED(hr))
    {
        return false;
    }

    if (FAILED(m_d3dDevice.As(&m_dxgiDevice)))
    {
        return false;
    }
    if (FAILED(m_d2dFactory->CreateDevice(m_dxgiDevice.Get(), &m_d2dDevice)))
    {
        return false;
    }
    if (FAILED(m_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &m_d2dContext)))
    {
        return false;
    }

    m_d2dContext->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    m_d2dContext->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

    if (FAILED(DCompositionCreateDevice(m_dxgiDevice.Get(), __uuidof(IDCompositionDevice), &m_dcompDevice)))
    {
        return false;
    }
    if (FAILED(m_dcompDevice->CreateTargetForHwnd(m_hwnd, TRUE, &m_dcompTarget)))
    {
        return false;
    }
    if (FAILED(m_dcompDevice->CreateVisual(&m_dcompVisual)))
    {
        return false;
    }
    if (FAILED(m_dcompTarget->SetRoot(m_dcompVisual.Get())))
    {
        return false;
    }

    return true;
}

void D2DDevice::DiscardDeviceResources()
{
    if (m_d2dContext)
    {
        g_Icons.ClearCacheForTarget(m_d2dContext.Get());
    }
    m_targetBitmap.Reset();
    m_swapChain.Reset();
    m_dcompVisual.Reset();
    m_dcompTarget.Reset();
    m_dcompDevice.Reset();
    m_d2dContext.Reset();
    m_d2dDevice.Reset();
    m_dxgiDevice.Reset();
    m_d3dDevice.Reset();
}

void D2DDevice::Shutdown()
{
    DiscardDeviceResources();
    m_fontLabel.Reset();
    m_fontSubtitle.Reset();
    m_fontTitle.Reset();
    m_dwriteFactory.Reset();
    m_d2dFactory.Reset();
}

bool D2DDevice::RecreateDeviceResources()
{
    int w = m_width;
    int h = m_height;
    DiscardDeviceResources();
    if (!CreateDeviceResources())
    {
        return false;
    }
    if (w > 0 && h > 0)
    {
        return EnsureSwapChain(w, h);
    }
    return true;
}

bool D2DDevice::EnsureSwapChain(int width, int height)
{
    if (width <= 0 || height <= 0 || !m_d2dContext)
    {
        return false;
    }
    if (m_swapChain && m_width == width && m_height == height && m_targetBitmap)
    {
        return true;
    }

    m_width = width;
    m_height = height;

    m_d2dContext->SetTarget(nullptr);
    m_targetBitmap.Reset();

    if (!m_swapChain)
    {
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory2> dxgiFactory;
        if (FAILED(m_dxgiDevice->GetAdapter(&adapter)))
        {
            return false;
        }
        if (FAILED(adapter->GetParent(IID_PPV_ARGS(&dxgiFactory))))
        {
            return false;
        }

        DXGI_SWAP_CHAIN_DESC1 desc = {};
        desc.Width = (UINT)width;
        desc.Height = (UINT)height;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount = 2;
        desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;

        if (FAILED(dxgiFactory->CreateSwapChainForComposition(m_dxgiDevice.Get(), &desc, nullptr, &m_swapChain)))
        {
            return false;
        }

        m_dcompVisual->SetContent(m_swapChain.Get());
        m_dcompDevice->Commit();
    }
    else
    {
        if (FAILED(m_swapChain->ResizeBuffers(2, (UINT)width, (UINT)height, DXGI_FORMAT_B8G8R8A8_UNORM, 0)))
        {
            return false;
        }
    }

    ComPtr<IDXGISurface> backBuffer;
    if (FAILED(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
    {
        return false;
    }

    D2D1_BITMAP_PROPERTIES1 bp = D2D1::BitmapProperties1(
        D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

    if (FAILED(m_d2dContext->CreateBitmapFromDxgiSurface(backBuffer.Get(), &bp, &m_targetBitmap)))
    {
        return false;
    }

    m_d2dContext->SetTarget(m_targetBitmap.Get());
    return true;
}

ID2D1Factory1* D2DDevice::Factory() const
{
    return m_d2dFactory.Get();
}

ID2D1DeviceContext* D2DDevice::Context() const
{
    return m_d2dContext.Get();
}

IDWriteFactory* D2DDevice::DWrite() const
{
    return m_dwriteFactory.Get();
}

IDWriteTextFormat* D2DDevice::FontTitle() const
{
    return m_fontTitle.Get();
}

IDWriteTextFormat* D2DDevice::FontSubtitle() const
{
    return m_fontSubtitle.Get();
}

IDWriteTextFormat* D2DDevice::FontLabel() const
{
    return m_fontLabel.Get();
}

bool D2DDevice::BeginFrame()
{
    if (!m_d2dContext || !m_swapChain || !m_targetBitmap)
    {
        return false;
    }
    m_d2dContext->BeginDraw();
    m_d2dContext->Clear(D2D1::ColorF(0, 0, 0, 0));
    return true;
}

bool D2DDevice::EndFrameAndPresent()
{
    HRESULT hr = m_d2dContext->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET)
    {
        RecreateDeviceResources();
        return false;
    }
    m_swapChain->Present(1, 0);
    return true;
}

int D2DDevice::Width() const
{
    return m_width;
}

int D2DDevice::Height() const
{
    return m_height;
}
