#include "IconManager.h"
#include "JsonUtil.h"
#include "shellapi.h"
#include "commctrl.h"
#include "commoncontrols.h"
#include "shlobj.h"

IconManager g_Icons;

IconManager::IconManager()
{
}

IconManager::~IconManager()
{
    ClearAllCaches();
}

bool IconManager::Initialize()
{
    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&m_wicFactory));
    return SUCCEEDED(hr);
}

void IconManager::ClearCacheForTarget(ID2D1RenderTarget* rt)
{
    m_cache.erase(rt);
}

void IconManager::ClearAllCaches()
{
    m_cache.clear();
}

std::wstring IconManager::MakeCacheKey(const IconRef& ref, const std::wstring& fallbackPath, bool isCategory)
{
    switch (ref.kind)
    {
    case IconKind::WinSystem:
        return L"sys|" + ref.source + L"|" + std::to_wstring(ref.index);
    case IconKind::CustomFile:
        return L"file|" + JsonUtil::ToLower(ref.source);
    case IconKind::FluentGlyph:
        return L"glyph|" + std::to_wstring(ref.index);
    case IconKind::AutoShell:
    default:
        return L"auto|" + std::to_wstring((int)isCategory) + L"|" + JsonUtil::ToLower(fallbackPath);
    }
}

ID2D1Bitmap* IconManager::GetBitmap(ID2D1RenderTarget* rt, const IconRef& ref, const std::wstring& fallbackPath, bool isCategory)
{
    if (!rt || !m_wicFactory)
    {
        return nullptr;
    }
    if (ref.kind == IconKind::FluentGlyph)
    {
        return nullptr;
    }

    std::wstring key = MakeCacheKey(ref, fallbackPath, isCategory);
    auto& targetMap = m_cache[rt];
    auto it = targetMap.find(key);
    if (it != targetMap.end())
    {
        return it->second.Get();
    }

    ComPtr<IWICBitmapSource> src = LoadWicSource(ref, fallbackPath, isCategory);
    if (!src)
    {
        targetMap[key] = nullptr;
        return nullptr;
    }

    ComPtr<IWICFormatConverter> conv;
    if (FAILED(m_wicFactory->CreateFormatConverter(&conv)))
    {
        return nullptr;
    }
    if (FAILED(conv->Initialize(src.Get(), GUID_WICPixelFormat32bppPBGRA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
    {
        return nullptr;
    }

    ComPtr<ID2D1Bitmap> bmp;
    if (FAILED(rt->CreateBitmapFromWicBitmap(conv.Get(), nullptr, &bmp)))
    {
        targetMap[key] = nullptr;
        return nullptr;
    }

    targetMap[key] = bmp;
    return bmp.Get();
}

ComPtr<IWICBitmapSource> IconManager::LoadWicSource(const IconRef& ref, const std::wstring& fallbackPath, bool isCategory)
{
    if (ref.kind == IconKind::WinSystem)
    {
        return ExtractDllIcon(ref.source.empty() ? L"imageres.dll" : ref.source, ref.index);
    }
    if (ref.kind == IconKind::CustomFile)
    {
        std::wstring ext;
        auto dot = ref.source.find_last_of(L'.');
        if (dot != std::wstring::npos)
        {
            ext = JsonUtil::ToLower(ref.source.substr(dot));
        }
        if (ext == L".exe" || ext == L".dll" || ext == L".lnk")
        {
            return ExtractShellIcon(ref.source, false);
        }
        auto img = LoadImageFile(ref.source);
        if (img)
        {
            return img;
        }
        return ExtractShellIcon(ref.source, false);
    }
    if (!fallbackPath.empty())
    {
        return ExtractShellIcon(fallbackPath, isCategory);
    }
    return nullptr;
}

ComPtr<IWICBitmapSource> IconManager::HIconToWic(HICON hIcon)
{
    if (!hIcon || !m_wicFactory)
    {
        return nullptr;
    }
    ComPtr<IWICBitmap> wicBmp;
    HRESULT hr = m_wicFactory->CreateBitmapFromHICON(hIcon, &wicBmp);
    if (FAILED(hr))
    {
        return nullptr;
    }
    return wicBmp;
}

ComPtr<IWICBitmapSource> IconManager::ExtractShellIcon(const std::wstring& path, bool isCategory)
{
    SHFILEINFOW sfi = {};
    DWORD flags = SHGFI_SYSICONINDEX;
    DWORD attrs = isCategory ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;

    DWORD_PTR res = SHGetFileInfoW(path.c_str(), attrs, &sfi, sizeof(sfi), flags);
    if (!res)
    {
        res = SHGetFileInfoW(path.c_str(), attrs, &sfi, sizeof(sfi), flags | SHGFI_USEFILEATTRIBUTES);
    }

    if (res)
    {
        IImageList* pImgList = nullptr;
        if (SUCCEEDED(SHGetImageList(SHIL_EXTRALARGE, IID_PPV_ARGS(&pImgList))) && pImgList)
        {
            HICON hIcon = nullptr;
            HRESULT hr = pImgList->GetIcon(sfi.iIcon, ILD_TRANSPARENT, &hIcon);
            pImgList->Release();
            if (SUCCEEDED(hr) && hIcon)
            {
                auto wic = HIconToWic(hIcon);
                DestroyIcon(hIcon);
                if (wic)
                {
                    return wic;
                }
            }
        }
    }

    SHFILEINFOW sfi2 = {};
    if (SHGetFileInfoW(path.c_str(), attrs, &sfi2, sizeof(sfi2), SHGFI_ICON | SHGFI_LARGEICON) && sfi2.hIcon)
    {
        auto wic = HIconToWic(sfi2.hIcon);
        DestroyIcon(sfi2.hIcon);
        return wic;
    }
    return nullptr;
}

ComPtr<IWICBitmapSource> IconManager::ExtractDllIcon(const std::wstring& dllName, int iconIndex)
{
    wchar_t sysDir[MAX_PATH] = {};
    GetSystemDirectoryW(sysDir, MAX_PATH);
    std::wstring fullPath = std::wstring(sysDir) + L"\\" + dllName;

    HICON hIcon = nullptr;
    UINT iconId = 0;
    UINT extracted = PrivateExtractIconsW(fullPath.c_str(), iconIndex, 64, 64, &hIcon, &iconId, 1, LR_DEFAULTCOLOR);
    if (extracted == 0 || !hIcon)
    {
        extracted = PrivateExtractIconsW(fullPath.c_str(), iconIndex, 48, 48, &hIcon, &iconId, 1, LR_DEFAULTCOLOR);
    }
    if (extracted > 0 && hIcon)
    {
        auto wic = HIconToWic(hIcon);
        DestroyIcon(hIcon);
        return wic;
    }
    return nullptr;
}

ComPtr<IWICBitmapSource> IconManager::LoadImageFile(const std::wstring& filePath)
{
    if (!m_wicFactory)
    {
        return nullptr;
    }
    ComPtr<IWICBitmapDecoder> decoder;
    if (FAILED(m_wicFactory->CreateDecoderFromFilename(
        filePath.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder)))
    {
        return nullptr;
    }
    ComPtr<IWICBitmapFrameDecode> frame;
    if (FAILED(decoder->GetFrame(0, &frame)))
    {
        return nullptr;
    }
    return frame;
}

const std::vector<WinIconCatalogEntry>& IconManager::GetWindowsSystemIcons()
{
    static const std::vector<WinIconCatalogEntry> catalog = {
        { L"Folder",       { IconKind::WinSystem, L"imageres.dll", 3   } },
        { L"Open Folder",  { IconKind::WinSystem, L"imageres.dll", 4   } },
        { L"Settings",     { IconKind::WinSystem, L"imageres.dll", 109 } },
        { L"Network",      { IconKind::WinSystem, L"imageres.dll", 25  } },
        { L"Lock",         { IconKind::WinSystem, L"imageres.dll", 54  } },
        { L"Shield",       { IconKind::WinSystem, L"imageres.dll", 73  } },
        { L"Monitor",      { IconKind::WinSystem, L"imageres.dll", 104 } },
        { L"Keyboard",     { IconKind::WinSystem, L"imageres.dll", 148 } },
        { L"Speaker",      { IconKind::WinSystem, L"imageres.dll", 125 } },
        { L"Hard Drive",   { IconKind::WinSystem, L"imageres.dll", 31  } },
        { L"Applications", { IconKind::WinSystem, L"imageres.dll", 11  } },
        { L"Documents",    { IconKind::WinSystem, L"imageres.dll", 107 } },
        { L"Pictures",     { IconKind::WinSystem, L"imageres.dll", 108 } },
        { L"Music",        { IconKind::WinSystem, L"imageres.dll", 103 } },
        { L"Videos",       { IconKind::WinSystem, L"imageres.dll", 178 } },
        { L"Downloads",    { IconKind::WinSystem, L"imageres.dll", 175 } },
        { L"Desktop",      { IconKind::WinSystem, L"imageres.dll", 174 } },
        { L"Star / Fav",   { IconKind::WinSystem, L"imageres.dll", 110 } },
        { L"Search",       { IconKind::WinSystem, L"imageres.dll", 168 } },
        { L"Globe / Web",  { IconKind::WinSystem, L"shell32.dll",  13  } },
        { L"Terminal",     { IconKind::WinSystem, L"imageres.dll", 262 } },
        { L"Tools / Gear", { IconKind::WinSystem, L"shell32.dll",  314 } },
        { L"User",         { IconKind::WinSystem, L"imageres.dll", 117 } },
        { L"Home",         { IconKind::WinSystem, L"imageres.dll", 206 } },
        { L"Recycle Bin",  { IconKind::WinSystem, L"imageres.dll", 50  } },
        { L"Power",        { IconKind::WinSystem, L"shell32.dll",  27  } },
        { L"Clock",        { IconKind::WinSystem, L"shell32.dll",  249 } },
        { L"Camera",       { IconKind::WinSystem, L"imageres.dll", 44  } }
    };
    return catalog;
}

const std::vector<WinIconCatalogEntry>& IconManager::GetFluentGlyphIcons()
{
    static const std::vector<WinIconCatalogEntry> glyphs = {
        { L"Folder",    { IconKind::FluentGlyph, L"", 0xE8B7 } },
        { L"Settings",  { IconKind::FluentGlyph, L"", 0xE713 } },
        { L"Network",   { IconKind::FluentGlyph, L"", 0xE968 } },
        { L"Wi-Fi",     { IconKind::FluentGlyph, L"", 0xE701 } },
        { L"Globe",     { IconKind::FluentGlyph, L"", 0xE774 } },
        { L"Lock",      { IconKind::FluentGlyph, L"", 0xE72E } },
        { L"Shield",    { IconKind::FluentGlyph, L"", 0xEA18 } },
        { L"Display",   { IconKind::FluentGlyph, L"", 0xE7F4 } },
        { L"Keyboard",  { IconKind::FluentGlyph, L"", 0xE765 } },
        { L"Volume",    { IconKind::FluentGlyph, L"", 0xE767 } },
        { L"Terminal",  { IconKind::FluentGlyph, L"", 0xE756 } },
        { L"Game",      { IconKind::FluentGlyph, L"", 0xE7FC } },
        { L"Apps",      { IconKind::FluentGlyph, L"", 0xE71D } },
        { L"Tools",     { IconKind::FluentGlyph, L"", 0xE90F } },
        { L"Code",      { IconKind::FluentGlyph, L"", 0xE943 } },
        { L"Search",    { IconKind::FluentGlyph, L"", 0xE721 } },
        { L"Star",      { IconKind::FluentGlyph, L"", 0xE734 } },
        { L"Home",      { IconKind::FluentGlyph, L"", 0xE80F } },
        { L"Music",     { IconKind::FluentGlyph, L"", 0xE8D6 } },
        { L"Photos",    { IconKind::FluentGlyph, L"", 0xEB9F } },
        { L"Video",     { IconKind::FluentGlyph, L"", 0xE714 } },
        { L"Document",  { IconKind::FluentGlyph, L"", 0xE7C3 } },
        { L"Download",  { IconKind::FluentGlyph, L"", 0xE896 } },
        { L"Cloud",     { IconKind::FluentGlyph, L"", 0xE753 } },
        { L"Palette",   { IconKind::FluentGlyph, L"", 0xE790 } },
        { L"Power",     { IconKind::FluentGlyph, L"", 0xE7E8 } },
        { L"Bluetooth", { IconKind::FluentGlyph, L"", 0xE702 } },
        { L"Lightning", { IconKind::FluentGlyph, L"", 0xE945 } }
    };
    return glyphs;
}

wchar_t IconManager::GetSmartCategoryGlyph(const std::wstring& name)
{
    std::wstring n = JsonUtil::ToLower(name);
    if (n.find(L"net") != std::wstring::npos || n.find(L"wifi") != std::wstring::npos)
    {
        return 0xE968;
    }
    if (n.find(L"sys") != std::wstring::npos || n.find(L"set") != std::wstring::npos)
    {
        return 0xE713;
    }
    if (n.find(L"game") != std::wstring::npos)
    {
        return 0xE7FC;
    }
    if (n.find(L"tool") != std::wstring::npos || n.find(L"util") != std::wstring::npos)
    {
        return 0xE90F;
    }
    if (n.find(L"app") != std::wstring::npos || n.find(L"prog") != std::wstring::npos)
    {
        return 0xE71D;
    }
    if (n.find(L"web") != std::wstring::npos || n.find(L"brows") != std::wstring::npos)
    {
        return 0xE774;
    }
    if (n.find(L"disp") != std::wstring::npos || n.find(L"mon") != std::wstring::npos)
    {
        return 0xE7F4;
    }
    if (n.find(L"dev") != std::wstring::npos || n.find(L"code") != std::wstring::npos)
    {
        return 0xE943;
    }
    if (n.find(L"mus") != std::wstring::npos || n.find(L"aud") != std::wstring::npos)
    {
        return 0xE8D6;
    }
    if (n.find(L"sec") != std::wstring::npos || n.find(L"lock") != std::wstring::npos)
    {
        return 0xE72E;
    }
    return 0xE8B7;
}
