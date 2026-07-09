#pragma once

#include "OcCaptureCardLib.h"

namespace OcCaptureCardInternalApi
{
    class CaptureCardInfo;
}

class OC_CAPTURECARDLIB_API OcCaptureCardInfo
{
public:
    virtual ~OcCaptureCardInfo();

    typedef enum
    {
        PCIeCard, UnknowType
    }OcCardType;
    virtual OcCardType GetCardType() const = 0;

    OcString GetCardPath() const;
    OcString GetCardName() const;
    bool IsInstallDriver() const;
    OcString GetDriverVesion() const;
    bool IsCanConnect() const;
    
    OcCaptureCardInfo* CloneCardDeviceInfo() const;

    bool operator == (const OcCaptureCardInfo & Info) const;
    bool operator != (const OcCaptureCardInfo & Info) const;


protected:
    friend class OcCaptureCardDiscovery;
    friend class OcCaptureCardPort;
    OcCaptureCardInfo();
    OcCaptureCardInternalApi::CaptureCardInfo * mCardInfo;
};
