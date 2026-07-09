#pragma once

#include "OcStreamLib.h"
#include "OcStreamBuffer.h"
#include "OcGenICamLib.h"
#include "OcDriverLib.h"

namespace OcStreamInternalApi
{
    class Stream;
}

class OcDriverStream;

class OC_STREAMLIB_API OcStream
{
public:
    OcResult QueueBuffer(OcStreamBuffer* Buffer);
    OcResult RetrieveBuffer(OcStreamBuffer** Buffer, size_t TimeOut = -1);

    typedef enum
    {
        SEQUENTIAL_MODE = 0,
        LATEST_MODE,
        DELETECACHE_MODE,
    }RetrieveBufferMode;
    OcResult SetRetrieveBufferMode(RetrieveBufferMode Mode = SEQUENTIAL_MODE);

    double GetStreamFrameRate() const;
    uint64_t GetStreamFrameCounter() const;
    uint64_t GetStreamErrorFrameCounter() const;
    double GetStreamBandwidth() const;

    uint64_t GetCurEffectBufferCount() const;

    OcString GetStreamLastErrorString() const;
    OcString GetStreamWarningString() const;

    bool IsOpen() const;
    size_t GetChannelID() const;

    typedef struct
    {
        uint64_t FrameCounter;
        double FrameRate;
        double Bandwidth;
        uint64_t ErrorFrameCounter;
        OcString LastErrorString;
        OcString WarningString;
    }StreamStateMsg;

private:
    friend class OcGigeDevice;
    friend class OcU3VDevice;
    friend class OcDevice;
    friend class OcU3VStream;
    friend class OcGigeStream;
    friend class OcDeviceProtocol;
    friend class OcGigeDeviceProtocol;
    friend class OcU3VDeviceProtocol;
    OcStream(OcStreamInternalApi::Stream &stream);
    virtual ~OcStream();
    OcResult CloseStream(StreamStateMsg * LastMsg = NULL);
    OcStreamInternalApi::Stream* mStream;
};
