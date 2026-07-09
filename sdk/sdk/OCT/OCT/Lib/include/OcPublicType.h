#pragma once

#include "OcTypesLib.h"


class OC_TYPESLIB_API OcSize
{
public:
    OcSize();
    OcSize(int32_t Width, int32_t Height);
    OcSize(const OcSize & Size);

    const OcSize &operator = (const OcSize & Size);
    bool operator == (const OcSize & Size) const;
    bool operator != (const OcSize & Size) const;

    bool IsEmpty() const;
    bool IsInvalid() const;

    int32_t Width;
    int32_t Height;
};

class OC_TYPESLIB_API OcPoint
{
public:
    OcPoint();
    OcPoint(int32_t x, int32_t y);
    OcPoint(const OcPoint & pt);

    const OcPoint &operator = (const OcPoint & pt);
    bool operator == (const OcPoint & pt) const;
    bool operator != (const OcPoint & pt) const;
    OcPoint operator + (const OcPoint & pt) const;
    OcPoint operator - (const OcPoint & pt) const;

    int32_t x;
    int32_t y;
};

class OC_TYPESLIB_API OcRect
{
public:
    OcRect();
    OcRect(int32_t Left, int32_t Top, int32_t Right, int32_t Bottom);
    OcRect(const OcPoint & LeftTop, const OcPoint & BottomRight);
    OcRect(const OcPoint & LeftTop, const OcSize & Size);
    OcRect(const OcRect & Rect);

    const OcRect &operator = (const OcRect & Rect);
    bool operator == (const OcRect & Rect) const;
    bool operator != (const OcRect & Rect) const;

    OcPoint GetLeftTopPt() const;
    OcSize GetSize() const;

    int32_t GetWidth() const;
    int32_t GetHeight() const;
    bool IsEmpty() const;
    bool IsInvalid() const;

    bool IsInRect(const OcRect & SubRect) const;
    bool IsInRect(const OcPoint & Pt) const;

    void InflateRect(int32_t l, int32_t t, int32_t r, int32_t b);

    OcPoint CenterPoint() const;

    int32_t Left;
    int32_t Top;
    int32_t Right;
    int32_t Bottom;
};

