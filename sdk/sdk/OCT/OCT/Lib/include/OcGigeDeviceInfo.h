#pragma once

#include "OcDeviceLib.h"
#include "OcDeviceInfo.h"


namespace OcDeviceInternalApi
{
    class DeviceInfo;
    class GigeDeviceInfo;
}

class OC_DEVICELIB_API OcGigeDeviceInfo :public OcDeviceInfo
{
public:
    virtual ~OcGigeDeviceInfo();

    typedef struct
    {
        OcString MAC;
        OcString IP;
        OcString SubnetMask;
        OcString Gateway;
    }NetworkConfig;

    static OcGigeDeviceInfo * CreateGigeDeviceInfo(OcGigeDeviceInfo * RefInfo, const NetworkConfig & DeviceNetwrokConfig);

    OcString GetLocalNetworkDescription() const;
    OcResult GetLocalNetworkConfig(NetworkConfig &Config) const;
    OcResult GetDeviceNetworkConfig(NetworkConfig &Config) const;
    OcString GetLocalIP() const;
    OcString GetDeviceIP() const;
    OcString GetSpecVersion() const;
    OcString GetDeviceName() const;
    double GetLinkSpeed() const;

    bool IsCanConnect() const;

    OcString GetManufacturerName() const;
    OcString GetModelName() const;
    OcString GetDeviceVersion() const;
    OcString GetManufacturerInfo() const;
    OcString GetSerialNumber() const;
    OcString GetUserDefinedName() const;

    bool IsDMZMode() const;
    OcResult GetDeviceMappingIP(OcString &IP) const;
    OcResult GetDeviceMappingMacAddr(OcString &Mac) const;


private:
    friend class OcDeviceInfo;
    const OcGigeDeviceInfo &operator = (const OcDriverInfo &Info);
    const OcGigeDeviceInfo &operator = (const OcGigeDeviceInfo &Info);
    OcGigeDeviceInfo();
    OcDeviceInternalApi::GigeDeviceInfo* mGigeDeviceInfo;
};

