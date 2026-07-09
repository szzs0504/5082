#pragma once

#include "OcCaptureCardLib.h"
#include "OcDeviceInfo.h"

namespace OcCaptureCardInternalApi
{
    class CardInterface;
}

class OcCaptureCardControl;

class OC_CAPTURECARDLIB_API OcCardInterface
{
public:

    typedef enum _InterfaceType_
    {
        U3VInterface = 0,
        GigeInterface,
        UnknowInterface,
    }InterfaceType;

    InterfaceType GetInterfaceType() const;

    virtual void FindDeviceEnable(bool Enable = true);
    virtual OcResult GetDeviceInfoList(std::vector<OcDeviceInfo*> & DeviceInfoList) = 0;

private:
    friend class OcCaptureCard;
    friend class OcCardGigeInterface;
    friend class OcCaptureCardControl;
    OcCardInterface();
    virtual ~OcCardInterface();
    static OcCardInterface * CreateCardInterface(OcCaptureCardControl * CardControl, const OcString & Port);
    OcCaptureCardInternalApi::CardInterface * mCardInterface;
};
