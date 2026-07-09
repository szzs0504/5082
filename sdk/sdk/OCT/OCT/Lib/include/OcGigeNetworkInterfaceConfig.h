#pragma once

#include "OcDeviceLib.h"
#include "OcGigeDeviceInfo.h"

namespace OcDeviceInternalApi
{
    class NetworkInterfaceConfig;
}

class OC_DEVICELIB_API OcGigeNetworkInterfaceConfig
{
public:
    virtual ~OcGigeNetworkInterfaceConfig();

    typedef enum
    {
        PersistentIP = 0x01 << 0,
        DHCP = 0x01 << 1,
        Mask = PersistentIP | DHCP,
    }LinkType;

    bool IsCapabilityEnable(LinkType Type) const;
    bool IsConfigurationEnable(LinkType Type) const;
    OcResult SetConfigurationEnable(LinkType Type);

    OcResult GetCurrectIP(OcGigeDeviceInfo::NetworkConfig &CurrectIP) const;
    OcResult GetPersistentIP(OcGigeDeviceInfo::NetworkConfig &PersistentIP) const;
    OcResult SetPersistentIP(OcGigeDeviceInfo::NetworkConfig &PersistentIP);

private:
    friend class OcGigeDevice;
    OcGigeNetworkInterfaceConfig();
    OcDeviceInternalApi::NetworkInterfaceConfig *mNetworkConfig;
};