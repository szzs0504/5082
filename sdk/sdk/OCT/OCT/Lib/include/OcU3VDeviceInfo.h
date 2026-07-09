#pragma once

#include "OcDeviceLib.h"
#include "OcDeviceInfo.h"


namespace OcDeviceInternalApi
{
    class DeviceInfo;
    class U3VDeviceInfo;
}

class OC_DEVICELIB_API OcU3VDeviceInfo :public OcDeviceInfo
{
public:
    virtual ~OcU3VDeviceInfo();

    OcString GetHostName() const;

    typedef enum
    {
        UsbUnknowSpeed = -1,
        UsbHighSpeed = 2,
        UsbSuperSpeed = 3,
    }UsbSpeed;
    UsbSpeed GetUsbSpeedType() const;
    UsbSpeed GetHostSpeedType() const;

    uint16_t GetVID() const;
    uint16_t GetPID() const;
    OcString GetGUID() const;

    double GetMaxElectricCurrent() const;

    bool IsCanConnect() const;

    OcString GetManufacturerName() const;
    OcString GetModelName() const;
    OcString GetFamilyName() const;
    OcString GetDeviceVersion() const;
    OcString GetManufacturerInfo() const;
    OcString GetSerialNumber() const;
    OcString GetUserDefinedName() const;

private:
    friend class OcDeviceInfo;
    friend class OcU3VDeviceProtocol;
    const OcU3VDeviceInfo &operator = (const OcDriverInfo &Info);
    const OcU3VDeviceInfo &operator = (const OcU3VDeviceInfo &Info);
    OcU3VDeviceInfo();
    OcDeviceInternalApi::U3VDeviceInfo* mU3VDeviceInfo;
};
