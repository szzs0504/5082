#pragma once

#include "OcStreamLib.h"
#include "OcStreamBuffer.h"
#include "OcPixelFormat.h"

class OC_STREAMLIB_API OcStreamImage : public OcStreamBuffer
{
public:

    uint8_t* GetPayloadData() const;

    uint64_t GetTimeStamp() const;
    uint64_t GetPixelFormat() const;
    uint64_t GetWidth() const;
    uint64_t GetHeight() const;
    uint64_t GetStartX() const;
    uint64_t GetStartY() const;
    uint64_t GetPaddingX() const;
    uint64_t GetPaddingY() const;

    uint64_t GetBitsPerPixel() const;
    uint64_t GetSize() const;

private:
    friend class OcStream;
    friend class OcStreamPacket;
    OcStreamImage();
    virtual ~OcStreamImage();
};
