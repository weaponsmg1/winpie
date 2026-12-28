#pragma once

#include "Types.h"
#include "d2d1_1.h"
#include "dwrite.h"

namespace D2DDraw
{
    void SoftShadowCircle(ID2D1RenderTarget* rt, D2D1_POINT_2F c, float r, float alpha);
    void GlassCircle(ID2D1RenderTarget* rt, D2D1_POINT_2F c, float r,
        const ColorRGBA& fill, const ColorRGBA& border, float borderW, float opa);
    void FluentGlyph(ID2D1RenderTarget* rt, IDWriteFactory* dw, wchar_t glyph,
        D2D1_POINT_2F c, float fontSize, const ColorRGBA& color, float opa);
    void ItemIcon(ID2D1RenderTarget* rt, IDWriteFactory* dw, const PieItem& item,
        D2D1_POINT_2F c, float iconSize, const ColorRGBA& tintColor, float opa);
    void WedgeBeam(ID2D1RenderTarget* rt, ID2D1Factory* factory, D2D1_POINT_2F c,
        float startAngle, float sweepAngle, float maxR, const ColorRGBA& col, float opa);
    void SliceArc(ID2D1RenderTarget* rt, ID2D1Factory* factory, D2D1_POINT_2F c,
        float rInner, float rOuter, float startRad, float sweepRad,
        const ColorRGBA& fillTop, const ColorRGBA& fillBot, const ColorRGBA& border, float borderW, float opa);
}
