#pragma once

#include "OcCaptureCardLib.h"
#include "OcCaptureCardInfo.h"
#include "OcGenINodeMap.h"
#include "OcCardInterface.h"
#include "OcDevice.h"

namespace OcCaptureCardInternalApi
{
    class CaptureCard;
}


class OC_CAPTURECARDLIB_API OcCaptureCard
{
public:
    static OcCaptureCard * CreateCaptureCardControl(OcCaptureCardInfo * Info, OcResult * Result = NULL);
    static OcResult DeleteCaptureCard(OcCaptureCard * &Card);
    static OcCardInterface * GetInterface(OcDeviceInfo * DeviceInfo);

    OcCaptureCardInfo * GetCardInfo() const;
    bool IsCanbeDeleted(OcResult * Result = NULL) const;
    OcGenINodeMap* GetNodeMap() const;
    OcResult GetInterfaceList(std::vector<OcCardInterface*>&InterfaceList) const;
    OcResult GetDeviceInfoList(std::vector<OcDeviceInfo*> & DeviceInfoList);
    OcDevice * CreateDevice(OcDeviceInfo* DeviceInfo, OcResult * Result = NULL);

    bool IsCertified() const;

private:
    OcCaptureCard();
    virtual ~OcCaptureCard();
    OcCaptureCardInternalApi::CaptureCard * mCard;
};
