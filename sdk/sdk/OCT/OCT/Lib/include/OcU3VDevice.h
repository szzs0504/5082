#pragma once

#include "OcDeviceLib.h"
#include "OcDevice.h"
#include "OcDeviceInfo.h"


class OC_DEVICELIB_API OcU3VDevice : public OcDevice
{
public:
    virtual ~OcU3VDevice();

    OcResult Connect();
    OcResult CreateAndOpenStream(size_t ChannelID = 0, size_t BufferCount = 32);
    OcResult CloseAndFreeStream(size_t ChannelID = 0, OcStream::StreamStateMsg * LastMsg = NULL);

private:
    friend class OcCaptureCard;
    friend class OcDevice;
    OcU3VDevice(OcDeviceInfo* DeviceInfo);
};
