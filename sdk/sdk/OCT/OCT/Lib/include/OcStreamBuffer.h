#pragma once

#include "OcStreamLib.h"

namespace OcStreamInternalApi
{
    class StreamBuffer;
}

class OC_STREAMLIB_API OcStreamBuffer
{
public:
    typedef enum
    {
        Image = 0x0001,
        UnKnowType = 0xFFFF,
    }OcPayloadType;
    
    OcPayloadType GetPayloadType() const;
    
    uint64_t GetBlockID() const;

    virtual uint8_t* GetPayloadData() const = 0;
    virtual uint64_t GetSize() const = 0;

    OcStreamBuffer * Clone() const;
    static OcResult ReleaseBuffer(OcStreamBuffer * Buffer);

private:
    friend class OcStream;
    friend class OcStreamPacket;
    friend class OcStreamImage;
    OcStreamInternalApi::StreamBuffer *mBuffer;
    OcStreamBuffer();
    virtual ~OcStreamBuffer();

private:
};

