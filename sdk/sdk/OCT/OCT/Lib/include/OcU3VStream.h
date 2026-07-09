#pragma once

#include "OcStreamLib.h"
#include "OcStream.h"

namespace OcStreamInternalApi
{
    class U3VStream;
    class U3VStreamRecovery;
}

class OC_STREAMLIB_API OcU3VStream : public OcStream
{
public:

private:
    friend class OcU3VDeviceProtocol;
    friend class OcU3VDevice;
    OcResult DeviceStreamRecovery(OcStreamInternalApi::U3VStreamRecovery & Recovery);
    OcU3VStream(OcStreamInternalApi::U3VStream &U3VStream);
    virtual ~OcU3VStream();
    OcStreamInternalApi::U3VStream* mU3VStream;
};
