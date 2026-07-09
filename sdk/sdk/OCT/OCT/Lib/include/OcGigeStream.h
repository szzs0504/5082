#pragma once

#include "OcStreamLib.h"
#include "OcStream.h"

namespace OcStreamInternalApi
{
    class Stream;
    class GigeStream;
    class GigeStreamRecovery;
}

class OC_STREAMLIB_API OcGigeStream : public OcStream
{
public:

    OcResult SetPacketResendEnable(bool Enable = true);
    OcResult SetPacketResendTimeoutMs(uint32_t TimeoutMs = 1000);

    uint64_t GetResendRequestCount() const;
    uint64_t GetResendRequestPacketCount() const;
    uint64_t GetResendRecoverPacketCount() const;

private:
    friend class OcGigeDeviceProtocol;
    friend class OcGigeDevice;
    OcResult DeviceStreamRecovery(OcStreamInternalApi::GigeStreamRecovery & Recovery);
    OcGigeStream(OcStreamInternalApi::Stream &Stream);
    OcResult CreateAndOpenStream(OcStreamInternalApi::GigeStream &GigeStream);
    virtual ~OcGigeStream();
    OcStreamInternalApi::GigeStream* mGigeStream;
};
