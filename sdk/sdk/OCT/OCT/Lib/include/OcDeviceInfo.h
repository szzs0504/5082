#pragma once

#include "OcDeviceLib.h"

namespace OcDeviceInternalApi
{
    class DeviceInfo;
}

class OcDriverInfo;

class OC_DEVICELIB_API OcDeviceInfo
{
public:
    virtual ~OcDeviceInfo();

    typedef enum
    { U3VDevice, GigeDevice, UnknowDevice }OcDeviceType;
    OcDeviceType GetDeviceType() const;

    typedef enum
    {
        Unknow = 0,
        Free,
        Control,
        Exclusive,
        ReadOnly,
    }OcAccessMode;
    OcAccessMode GetDeviceAccessMode() const;

    OcString GetDevicePath() const;
    virtual OcString GetDeviceName() const;
    bool IsInstallDriver() const;
    OcString GetDriverVesion() const;
    virtual bool IsCanConnect() const = 0;
    bool IsCaptureCardDevice() const;
    bool IsRdmaConnected() const;
    OcDeviceInfo* CloneDeviceInfo() const;

    virtual OcString GetManufacturerName() const;
    virtual OcString GetModelName() const;
    virtual OcString GetFamilyName() const;
    virtual OcString GetDeviceVersion() const;
    virtual OcString GetManufacturerInfo() const;
    virtual OcString GetSerialNumber() const;
    virtual OcString GetUserDefinedName() const;

    bool operator == (const OcDeviceInfo & Info) const;
    bool operator != (const OcDeviceInfo & Info) const;

private:
    friend class OcDeviceProtocol;
    friend class OcU3VDeviceProtocol;
    friend class OcGigeDeviceProtocol;
    friend class OcDeviceDiscovery;
    friend class OcDeviceIPort;
    friend class OcU3VDeviceInfo;
    friend class OcGigeDeviceInfo;
    friend class OcDevice;
    friend class OcCaptureCardControl;
    static OcDeviceInfo* CreateDeviceInfo(OcDriverInfo* Info);
    OcDeviceInfo &operator = (OcDriverInfo &Info);
    const OcDeviceInfo &operator = (const OcDeviceInfo &Info);
    OcDeviceInfo();
    OcDeviceInternalApi::DeviceInfo *mDeviceInfo;
};