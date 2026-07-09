#pragma once

#include "OcDeviceLib.h"
#include "OcDeviceInfo.h"

namespace OcDeviceInternalApi
{
    class DeviceDiscovery;
}

class OC_DEVICELIB_API OcDeviceDiscovery
{
public:
    typedef enum
    {
        Gige_Device = 0x01<<0,
        U3V_Device = 0x01<<1,
        ALL_Device = Gige_Device | U3V_Device,
    }DeviceType;
    
    OcDeviceDiscovery(DeviceType Type = ALL_Device);
    virtual ~OcDeviceDiscovery();

    OcResult SetCrossNetworkIPList(std::vector<OcString>&IPList);
    OcResult Find();
    size_t GetDeviceCount() const;
    OcDeviceInfo* GetDeviceInfo(const size_t uIndex) const;
    void ClearAllDeviceList();

    OcDeviceInfo * FindDevice(const OcString & Info, int32_t TimeOut = -1);

    OcString GetSdkVersion() const;

private:
    OcDeviceInternalApi::DeviceDiscovery *mDeviceDiscovery;
};
