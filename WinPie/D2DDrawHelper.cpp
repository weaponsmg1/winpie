#include "D2DDrawHelper.h"
#include "IconManager.h"
#include "wrl/client.h"

using Microsoft::WRL::ComPtr;

namespace D2DDraw
{
    void SoftShadowCircle(ID2D1RenderTarget* rt, D2D1_POINT_2F c, float r, float alpha)
    {
        if (alpha <= 0.01f)
        {
            return;
        }
        D2D1_GRADIENT_STOP stops[3] = {
            { 0.55f, D2D1::ColorF(0, 0, 0, 0.34f * alpha) },
            { 0.80f, D2D1::ColorF(0, 0, 0, 0.14f * alpha) },
            { 1.00f, D2D1::ColorF(0, 0, 0, 0.0f) }
        };
        ComPtr<ID2D1GradientStopCollection> col;
        rt->CreateGradientStopCollection(stops, 3, &col);
        ComPtr<ID2D1RadialGradientBrush> brush;
        D2D1_POINT_2F sc = { c.x, c.y + r * 0.14f };
        float sr = r * 1.42f;
        rt->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties(sc, { 0, 0 }, sr, sr), col.Get(), &brush);
        rt->FillEllipse(D2D1::Ellipse(sc, sr, sr), brush.Get());
    }

    void GlassCircle(ID2D1RenderTarget* rt, D2D1_POINT_2F c, float r,
        const ColorRGBA& fill, const ColorRGBA& border, float borderW, float opa)
    {
        ColorRGBA topCol = ColorRGBA::Lerp(fill, ColorRGBA::FromRGBA(255, 255, 255, 255), 0.08f);
        topCol.a = fill.a;
        ColorRGBA botCol = ColorRGBA::Lerp(fill, ColorRGBA::FromRGBA(0, 0, 0, 255), 0.10f);
        botCol.a = fill.a;

        D2D1_GRADIENT_STOP stops[2] = {
            { 0.0f, topCol.ToD2D(opa) },
            { 1.0f, botCol.ToD2D(opa) }
        };
        ComPtr<ID2D1GradientStopCollection> col;
        rt->CreateGradientStopCollection(stops, 2, &col);
        ComPtr<ID2D1LinearGradientBrush> lgb;
        rt->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties({ c.x - r * 0.6f, c.y - r }, { c.x + r * 0.6f, c.y + r }),
            col.Get(), &lgb);

        rt->FillEllipse(D2D1::Ellipse(c, r, r), lgb.Get());

        if (borderW > 0.05f)
        {
            ComPtr<ID2D1SolidColorBrush> borderBrush;
            rt->CreateSolidColorBrush(border.ToD2D(opa), &borderBrush);
            rt->DrawEllipse(D2D1::Ellipse(c, r - borderW * 0.5f, r - borderW * 0.5f), borderBrush.Get(), borderW);
        }
    }

    void FluentGlyph(ID2D1RenderTarget* rt, IDWriteFactory* dw, wchar_t glyph,
        D2D1_POINT_2F c, float fontSize, const ColorRGBA& color, float opa)
    {
        ComPtr<IDWriteTextFormat> fmt;
        dw->CreateTextFormat(WinSystemInfo::GetIconFontName(), nullptr, DWRITE_FONT_WEIGHT_REGULAR,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, fontSize, L"en-us", &fmt);
        if (!fmt)
        {
            return;
        }
        fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        ComPtr<ID2D1SolidColorBrush> brush;
        rt->CreateSolidColorBrush(color.ToD2D(opa), &brush);
        wchar_t str[2] = { glyph, 0 };
        D2D1_RECT_F rc = D2D1::RectF(c.x - fontSize, c.y - fontSize, c.x + fontSize, c.y + fontSize);
        rt->DrawTextW(str, 1, fmt.Get(), rc, brush.Get());
    }

    void ItemIcon(ID2D1RenderTarget* rt, IDWriteFactory* dw, const PieItem& item,
        D2D1_POINT_2F c, float iconSize, const ColorRGBA& tintColor, float opa)
    {
        if (item.icon.kind == IconKind::FluentGlyph)
        {
            wchar_t g = item.icon.index ? (wchar_t)item.icon.index : IconManager::GetSmartCategoryGlyph(item.label);
            FluentGlyph(rt, dw, g, c, iconSize * 0.78f, tintColor, opa);
            return;
        }

        ID2D1Bitmap* bmp = g_Icons.GetBitmap(rt, item.icon, item.path, item.isCategory);
        if (bmp)
        {
            float half = iconSize * 0.5f;
            D2D1_RECT_F dst = D2D1::RectF(c.x - half, c.y - half, c.x + half, c.y + half);
            rt->DrawBitmap(bmp, dst, opa, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }
        else
        {
            wchar_t g = item.isCategory ? IconManager::GetSmartCategoryGlyph(item.label) : 0xE71D;
            FluentGlyph(rt, dw, g, c, iconSize * 0.72f, tintColor, opa);
        }
    }

    void WedgeBeam(ID2D1RenderTarget* rt, ID2D1Factory* factory, D2D1_POINT_2F c,
        float startAngle, float sweepAngle, float maxR, const ColorRGBA& col, float opa)
    {
        if (opa <= 0.01f)
        {
            return;
        }

        ComPtr<ID2D1PathGeometry> geo;
        if (FAILED(factory->CreatePathGeometry(&geo)))
        {
            return;
        }
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(geo->Open(&sink)))
        {
            return;
        }

        D2D1_POINT_2F p1 = { c.x + std::cos(startAngle) * maxR, c.y + std::sin(startAngle) * maxR };
        D2D1_POINT_2F p2 = { c.x + std::cos(startAngle + sweepAngle) * maxR, c.y + std::sin(startAngle + sweepAngle) * maxR };

        sink->BeginFigure(c, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLine(p1);
        sink->AddArc(D2D1::ArcSegment(p2, D2D1::SizeF(maxR, maxR), 0.0f,
            D2D1_SWEEP_DIRECTION_CLOCKWISE, sweepAngle > 3.14159265f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();

        D2D1_GRADIENT_STOP stops[3] = {
            { 0.08f, col.ToD2D(opa * 0.95f) },
            { 0.45f, col.ToD2D(opa * 0.45f) },
            { 1.00f, col.ToD2D(0.0f) }
        };
        ComPtr<ID2D1GradientStopCollection> stopCol;
        rt->CreateGradientStopCollection(stops, 3, &stopCol);
        ComPtr<ID2D1RadialGradientBrush> rBrush;
        rt->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties(c, { 0, 0 }, maxR, maxR), stopCol.Get(), &rBrush);

        rt->FillGeometry(geo.Get(), rBrush.Get());
    }

    void SliceArc(ID2D1RenderTarget* rt, ID2D1Factory* factory, D2D1_POINT_2F c,
        float rInner, float rOuter, float startRad, float sweepRad,
        const ColorRGBA& fillTop, const ColorRGBA& fillBot, const ColorRGBA& border, float borderW, float opa)
    {
        ComPtr<ID2D1PathGeometry> geo;
        if (FAILED(factory->CreatePathGeometry(&geo)))
        {
            return;
        }
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(geo->Open(&sink)))
        {
            return;
        }

        float endRad = startRad + sweepRad;
        D2D1_POINT_2F pOut1 = { c.x + std::cos(startRad) * rOuter, c.y + std::sin(startRad) * rOuter };
        D2D1_POINT_2F pOut2 = { c.x + std::cos(endRad) * rOuter, c.y + std::sin(endRad) * rOuter };
        D2D1_POINT_2F pIn1 = { c.x + std::cos(endRad) * rInner, c.y + std::sin(endRad) * rInner };
        D2D1_POINT_2F pIn2 = { c.x + std::cos(startRad) * rInner, c.y + std::sin(startRad) * rInner };

        D2D1_ARC_SIZE arcSz = (sweepRad > 3.14159265f) ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL;

        sink->BeginFigure(pOut1, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddArc(D2D1::ArcSegment(pOut2, { rOuter, rOuter }, 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, arcSz));
        sink->AddLine(pIn1);
        sink->AddArc(D2D1::ArcSegment(pIn2, { rInner, rInner }, 0.0f, D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE, arcSz));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();

        D2D1_GRADIENT_STOP stops[2] = {
            { 0.0f, fillTop.ToD2D(opa) },
            { 1.0f, fillBot.ToD2D(opa) }
        };
        ComPtr<ID2D1GradientStopCollection> col;
        rt->CreateGradientStopCollection(stops, 2, &col);
        ComPtr<ID2D1LinearGradientBrush> lgb;
        rt->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties({ c.x - rOuter, c.y - rOuter }, { c.x + rOuter, c.y + rOuter }),
            col.Get(), &lgb);

        rt->FillGeometry(geo.Get(), lgb.Get());

        if (borderW > 0.05f)
        {
            ComPtr<ID2D1SolidColorBrush> br;
            rt->CreateSolidColorBrush(border.ToD2D(opa), &br);
            rt->DrawGeometry(geo.Get(), br.Get(), borderW);
        }
    }
}
