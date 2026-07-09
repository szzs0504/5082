#pragma once

#include "OcCaptureCardLib.h"
#include "OcCardInterface.h"
#include "OcGigeDeviceInfo.h"

namespace OcCaptureCardInternalApi
{
    class CardGigeInterface;
}

class OC_CAPTURECARDLIB_API OcCardGigeInterface : public OcCardInterface
{
public:
    
    void FindDeviceEnable(bool Enable = true);
    OcResult SetCrossNetworkIPList(std::vector<OcString>&IPList);
    OcResult GetDeviceInfoList(std::vector<OcDeviceInfo*> & DeviceInfoList);

    OcResult ConfigureDeviceIP(OcGigeDeviceInfo::NetworkConfig & NewDeviceIP);

private:
    friend class OcCardInterface;
    friend class OcCaptureCardControl;
    OcCardGigeInterface();
    virtual ~OcCardGigeInterface();
    OcResult CreateCardGigeInterface();
    OcCaptureCardInternalApi::CardGigeInterface * mCardGigeInterface;
};
