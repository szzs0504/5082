#pragma once

#include "OcCaptureCardInfo.h"

class OC_CAPTURECARDLIB_API OcPCIeCardInfo : public OcCaptureCardInfo
{
public:
    virtual ~OcPCIeCardInfo();

    OcCardType GetCardType() const;

    uint32_t GetPCIeBusNumber() const;
    uint32_t GetPCIeDeviceNumber() const;
    uint32_t GetPCIeFunctionNumber() const;

    uint16_t GetPCIeVendorID() const;
    uint16_t GetPCIeDeviceID() const;

#pragma pack(push, 1)
    typedef struct
    {
        uint32_t MaxPayloadSizeSupported;
        uint32_t MaxPayloadSize;
        double CurrentLinkSpeeds;
        uint32_t NegotiatedLinkWidth;
    }PCIeCapabilityMsg;
#pragma pack(pop)

    OcResult GetPCIeCapabilityMessage(PCIeCapabilityMsg & Msg) const;



private:
    friend class OcCaptureCardDiscovery;
    friend class OcCaptureCardInfo;
    OcPCIeCardInfo();
};
