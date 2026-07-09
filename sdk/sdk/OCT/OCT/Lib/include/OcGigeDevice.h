#pragma once

#include "OcDeviceLib.h"
#include "OcDevice.h"
#include "OcGigeDeviceInfo.h"
#include "OcGigeNetworkInterfaceConfig.h"

class OC_DEVICELIB_API OcGigeDevice : public OcDevice
{
public:
    virtual ~OcGigeDevice();

    OcResult Connect();
    OcResult CreateAndOpenStream(
        uint32_t ChannelID = 0
        , const OcString &LocalIP = OcString()
        , uint16_t LocalPort = 0
        , uint32_t NetworkInterface = 0
        , uint32_t BufferCount = 32);
    OcResult CloseAndFreeStream(size_t ChannelID = 0, OcStream::StreamStateMsg * LastMsg = NULL);

    OcResult NegotiatePacketSize(
        uint32_t DefaultPacketSize = 0
        , uint32_t ChannelID = 0
        , const OcString &LocalIP = OcString()
        , uint16_t LocalPort = 0
        , uint32_t NetworkInterface = 0);

    OcGigeNetworkInterfaceConfig* GetDeviceNetworkInterfaceConfig(uint32_t NetworkInterface = 0);

    static OcResult ConfigureDeviceIP(OcGigeDeviceInfo::NetworkConfig &NewDeviceIP);

private:
    friend class OcCaptureCard;
    friend class OcDevice;
    OcGigeDevice(OcDeviceInfo* DeviceInfo);
};
