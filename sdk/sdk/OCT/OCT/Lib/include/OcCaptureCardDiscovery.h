#pragma once

#include "OcCaptureCardLib.h"
#include "OcCaptureCardInfo.h"

namespace OcCaptureCardInternalApi
{
    class CaptureCardDiscovery;
}

class OC_CAPTURECARDLIB_API OcCaptureCardDiscovery
{
public:
    OcCaptureCardDiscovery();
    virtual ~OcCaptureCardDiscovery();

    OcResult FindCaptureCard();
    size_t GetCaptureCardCount() const;
    OcCaptureCardInfo* GetCaptureCardInfo(const size_t uIndex) const;

private:
    OcCaptureCardInternalApi::CaptureCardDiscovery * mCardDiscovery;
};
