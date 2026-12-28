#include "SettingsControls.h"
#include "commdlg.h"
#include "shobjidl.h"
#include "wrl/client.h"

using Microsoft::WRL::ComPtr;

FluentPalette FluentPalette::FromSystem()
{
    FluentPalette p;
    p.isLight = WinSystemInfo::IsSystemLightTheme();
    p.accent = WinSystemInfo::GetSystemAccentColor();

    if (p.isLight)
    {
        p.cardFill = ColorRGBA::FromRGBA(255, 255, 255, 195);
        p.cardHover = ColorRGBA::FromRGBA(255, 255, 255, 230);
        p.cardBorder = ColorRGBA::FromRGBA(0, 0, 0, 22);
        p.controlFill = ColorRGBA::FromRGBA(255, 255, 255, 215);
        p.controlHover = ColorRGBA::FromRGBA(246, 248, 252, 245);
        p.textPrimary = ColorRGBA::FromRGBA(24, 26, 30, 255);
        p.textSecondary = ColorRGBA::FromRGBA(95, 100, 112, 255);
        p.sidebarActive = ColorRGBA::FromRGBA(0, 0, 0, 14);
    }
    else
    {
        p.cardFill = ColorRGBA::FromRGBA(42, 44, 52, 185);
        p.cardHover = ColorRGBA::FromRGBA(54, 58, 68, 215);
        p.cardBorder = ColorRGBA::FromRGBA(255, 255, 255, 24);
        p.controlFill = ColorRGBA::FromRGBA(52, 56, 66, 200);
        p.controlHover = ColorRGBA::FromRGBA(66, 70, 82, 235);
        p.textPrimary = ColorRGBA::FromRGBA(246, 248, 252, 255);
        p.textSecondary = ColorRGBA::FromRGBA(168, 174, 188, 255);
        p.sidebarActive = ColorRGBA::FromRGBA(255, 255, 255, 18);
    }
    return p;
}

namespace FluentUI
{
    bool PtInRectF(D2D1_POINT_2F pt, D2D1_RECT_F rc)
    {
        return pt.x >= rc.left && pt.x <= rc.right && pt.y >= rc.top && pt.y <= rc.bottom;
    }

    void DrawCard(ID2D1RenderTarget* rt, D2D1_RECT_F rc, const FluentPalette& pal, bool hover)
    {
        D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, 8.0f, 8.0f);
        ComPtr<ID2D1SolidColorBrush> fillBr;
        ComPtr<ID2D1SolidColorBrush> bordBr;
        rt->CreateSolidColorBrush((hover ? pal.cardHover : pal.cardFill).ToD2D(), &fillBr);
        rt->CreateSolidColorBrush(pal.cardBorder.ToD2D(), &bordBr);
        rt->FillRoundedRectangle(rr, fillBr.Get());
        rt->DrawRoundedRectangle(rr, bordBr.Get(), 1.0f);
    }

    void DrawButton(ID2D1RenderTarget* rt, IDWriteTextFormat* font, D2D1_RECT_F rc,
        const std::wstring& text, const FluentPalette& pal, bool primary, bool hover)
    {
        D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, 6.0f, 6.0f);
        ColorRGBA fill = primary
            ? (hover ? ColorRGBA::Lerp(pal.accent, ColorRGBA::FromRGBA(255, 255, 255, 255), 0.12f) : pal.accent)
            : (hover ? pal.controlHover : pal.controlFill);
        ColorRGBA border = primary ? pal.accent : pal.cardBorder;
        ColorRGBA txt = primary ? ColorRGBA::FromRGBA(255, 255, 255, 255) : pal.textPrimary;

        ComPtr<ID2D1SolidColorBrush> fBr;
        ComPtr<ID2D1SolidColorBrush> bBr;
        ComPtr<ID2D1SolidColorBrush> tBr;
        rt->CreateSolidColorBrush(fill.ToD2D(), &fBr);
        rt->CreateSolidColorBrush(border.ToD2D(), &bBr);
        rt->CreateSolidColorBrush(txt.ToD2D(), &tBr);

        rt->FillRoundedRectangle(rr, fBr.Get());
        rt->DrawRoundedRectangle(rr, bBr.Get(), 1.0f);

        font->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        rt->DrawTextW(text.c_str(), (UINT32)text.size(), font, rc, tBr.Get());
    }

    void DrawToggle(ID2D1RenderTarget* rt, D2D1_RECT_F rc, bool on, const FluentPalette& pal, bool hover)
    {
        float h = rc.bottom - rc.top;
        float rad = h * 0.5f;
        D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, rad, rad);

        ColorRGBA fill = on ? pal.accent : (hover ? pal.controlHover : pal.controlFill);
        ColorRGBA border = on ? pal.accent : pal.textSecondary;

        ComPtr<ID2D1SolidColorBrush> fBr;
        ComPtr<ID2D1SolidColorBrush> bBr;
        ComPtr<ID2D1SolidColorBrush> knobBr;
        rt->CreateSolidColorBrush(fill.ToD2D(), &fBr);
        rt->CreateSolidColorBrush(border.ToD2D(on ? 1.0f : 0.45f), &bBr);
        ColorRGBA knobCol = on ? ColorRGBA::FromRGBA(255, 255, 255, 255) : pal.textSecondary;
        rt->CreateSolidColorBrush(knobCol.ToD2D(), &knobBr);

        rt->FillRoundedRectangle(rr, fBr.Get());
        rt->DrawRoundedRectangle(rr, bBr.Get(), 1.2f);

        float knobR = (h * 0.5f) - 4.0f + (hover ? 0.6f : 0.0f);
        float cx = on ? (rc.right - rad) : (rc.left + rad);
        float cy = (rc.top + rc.bottom) * 0.5f;
        rt->FillEllipse(D2D1::Ellipse({ cx, cy }, knobR, knobR), knobBr.Get());
    }

    void DrawSlider(ID2D1RenderTarget* rt, D2D1_RECT_F trackRc, float val, float minV, float maxV,
        const FluentPalette& pal, bool active)
    {
        float t = std::clamp((val - minV) / std::max(0.0001f, maxV - minV), 0.0f, 1.0f);
        float cy = (trackRc.top + trackRc.bottom) * 0.5f;
        float xFill = trackRc.left + (trackRc.right - trackRc.left) * t;

        ComPtr<ID2D1SolidColorBrush> bgBr;
        ComPtr<ID2D1SolidColorBrush> accBr;
        ComPtr<ID2D1SolidColorBrush> knobBr;
        rt->CreateSolidColorBrush(pal.textSecondary.ToD2D(0.35f), &bgBr);
        rt->CreateSolidColorBrush(pal.accent.ToD2D(), &accBr);
        rt->CreateSolidColorBrush(ColorRGBA::FromRGBA(255, 255, 255, 255).ToD2D(), &knobBr);

        D2D1_ROUNDED_RECT bgLine = D2D1::RoundedRect(D2D1::RectF(trackRc.left, cy - 2.0f, trackRc.right, cy + 2.0f), 2.0f, 2.0f);
        D2D1_ROUNDED_RECT fgLine = D2D1::RoundedRect(D2D1::RectF(trackRc.left, cy - 2.0f, xFill, cy + 2.0f), 2.0f, 2.0f);
        rt->FillRoundedRectangle(bgLine, bgBr.Get());
        rt->FillRoundedRectangle(fgLine, accBr.Get());

        float outerR = active ? 9.5f : 8.5f;
        float innerR = active ? 5.2f : 4.2f;
        rt->FillEllipse(D2D1::Ellipse({ xFill, cy }, outerR, outerR), knobBr.Get());
        rt->FillEllipse(D2D1::Ellipse({ xFill, cy }, innerR, innerR), accBr.Get());
    }

    void DrawColorSwatch(ID2D1RenderTarget* rt, D2D1_RECT_F rc, const ColorRGBA& col,
        const FluentPalette& pal, bool hover)
    {
        D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, 6.0f, 6.0f);
        ComPtr<ID2D1SolidColorBrush> fBr;
        ComPtr<ID2D1SolidColorBrush> bBr;
        ColorRGBA opaque = col;
        opaque.a = 1.0f;
        rt->CreateSolidColorBrush(opaque.ToD2D(), &fBr);
        rt->CreateSolidColorBrush((hover ? pal.accent : pal.cardBorder).ToD2D(), &bBr);
        rt->FillRoundedRectangle(rr, fBr.Get());
        rt->DrawRoundedRectangle(rr, bBr.Get(), hover ? 2.0f : 1.0f);
    }

    bool PickColorDialog(HWND owner, ColorRGBA& inOutColor)
    {
        static COLORREF customColors[16] = {};
        CHOOSECOLORW cc = {};
        cc.lStructSize = sizeof(cc);
        cc.hwndOwner = owner;
        cc.lpCustColors = customColors;
        cc.rgbResult = inOutColor.ToColorRef();
        cc.Flags = CC_FULLOPEN | CC_RGBINIT;
        if (ChooseColorW(&cc))
        {
            inOutColor = ColorRGBA::FromColorRef(cc.rgbResult, inOutColor.a);
            return true;
        }
        return false;
    }

    bool OpenFileDialog(HWND owner, const wchar_t* filter, std::wstring& outPath)
    {
        wchar_t buf[MAX_PATH] = {};
        OPENFILENAMEW ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = owner;
        ofn.lpstrFilter = filter;
        ofn.lpstrFile = buf;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetOpenFileNameW(&ofn))
        {
            outPath = buf;
            return true;
        }
        return false;
    }

    bool SaveFileDialog(HWND owner, const wchar_t* filter, const wchar_t* defExt,
        const std::wstring& defaultName, std::wstring& outPath)
    {
        wchar_t buf[MAX_PATH] = {};
        wcsncpy_s(buf, defaultName.c_str(), MAX_PATH - 1);
        OPENFILENAMEW ofn = {};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = owner;
        ofn.lpstrFilter = filter;
        ofn.lpstrFile = buf;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrDefExt = defExt;
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetSaveFileNameW(&ofn))
        {
            outPath = buf;
            return true;
        }
        return false;
    }

    bool PickFolderDialog(HWND owner, std::wstring& outFolder)
    {
        ComPtr<IFileOpenDialog> dlg;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
        {
            return false;
        }
        DWORD opts = 0;
        dlg->GetOptions(&opts);
        dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        if (SUCCEEDED(dlg->Show(owner)))
        {
            ComPtr<IShellItem> item;
            if (SUCCEEDED(dlg->GetResult(&item)))
            {
                PWSTR pszPath = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath)
                {
                    outFolder = pszPath;
                    CoTaskMemFree(pszPath);
                    return true;
                }
            }
        }
        return false;
    }
}
