#pragma once

#include "Types.h"
#include "wincodec.h"
#include "wrl/client.h"
#include "unordered_map"
#include "vector"

using Microsoft::WRL::ComPtr;

struct WinIconCatalogEntry
{
    std::wstring name;
    IconRef ref;
};

class IconManager
{
public:
    IconManager();
    ~IconManager();

    bool Initialize();

    ID2D1Bitmap* GetBitmap(ID2D1RenderTarget* rt, const IconRef& ref, const std::wstring& fallbackPath, bool isCategory);
    void ClearCacheForTarget(ID2D1RenderTarget* rt);
    void ClearAllCaches();

    static const std::vector<WinIconCatalogEntry>& GetWindowsSystemIcons();
    static const std::vector<WinIconCatalogEntry>& GetFluentGlyphIcons();
    static wchar_t GetSmartCategoryGlyph(const std::wstring& name);

private:
    ComPtr<IWICBitmapSource> LoadWicSource(const IconRef& ref, const std::wstring& fallbackPath, bool isCategory);
    ComPtr<IWICBitmapSource> ExtractShellIcon(const std::wstring& path, bool isCategory);
    ComPtr<IWICBitmapSource> ExtractDllIcon(const std::wstring& dllName, int iconIndex);
    ComPtr<IWICBitmapSource> LoadImageFile(const std::wstring& filePath);
    ComPtr<IWICBitmapSource> HIconToWic(HICON hIcon);

    static std::wstring MakeCacheKey(const IconRef& ref, const std::wstring& fallbackPath, bool isCategory);

    ComPtr<IWICImagingFactory> m_wicFactory;
    std::unordered_map<ID2D1RenderTarget*, std::unordered_map<std::wstring, ComPtr<ID2D1Bitmap>>> m_cache;
};

extern IconManager g_Icons;
