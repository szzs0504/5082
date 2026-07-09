#pragma once

#include "OcDeviceLib.h"
#include "OcGenINodeMap.h"
#include "OcDeviceInfo.h"
#include "OcDeviceEvent.h"
#include "OcStreamLib.h"
#include "OcStream.h"

namespace OcDeviceInternalApi
{
    class Device;
}

namespace OcGenInternalApi
{
    class OcGenINodeMapRef;
}

class OC_DEVICELIB_API OcDevice
{
public:
    virtual ~OcDevice();

    static OcDevice* CreateDevice(OcDeviceInfo* DeviceInfo, OcResult * Result = NULL);

    OcDeviceInfo::OcDeviceType GetDeviceType() const;

    virtual OcResult Connect();
    void DisConnect();
    bool IsConnecting() const;
    bool IsCertified() const;

    OcStream* GetStream(size_t ChannelID = 0) const;
    bool IsStreamOpen(size_t ChannelID = 0) const;
    size_t GetStreamCounter() const;

    OcGenINodeMap* GetNodeMap() const;
    OcDeviceInfo* GetDeviceInfo() const;

    size_t GetXMLFileSize() const;
    const uint8_t* GetXMLFileBuffer() const;
    typedef enum { ZipCompression, Uncompression, UnKnowType }XMLFileType;
    XMLFileType GetXMLFileType() const;

    OcResult SetHeartbeatEnable(bool Enable = true);
    OcResult SetHeartbeatTime(uint32_t TimeOut = 3000);

    OcResult SetCommandRetryCount(uint32_t RetryCnt = 1);

    OcResult SetDeviceAutoRecovery(bool Enable = false);

    OcResult RegisterCallBack(OcDeviceEvent* CallBackClass, OcDeviceEvent::EventType Type);
    OcResult UnregisterCallBack(OcDeviceEvent* CallBackClass, OcDeviceEvent::EventType Type);
    
    virtual OcResult CloseAndFreeStream(size_t ChannelID = 0, OcStream::StreamStateMsg * LastMsg = NULL);

private:
    friend class OcStream;
    friend class OcU3VDevice;
    friend class OcGigeDevice;
    friend class OcGenINodeMap;
    friend class OcGenInternalApi::OcGenINodeMapRef;
    friend class OcDeviceProtocol;
    friend class OcGigeDeviceProtocol;
    friend class OcU3VDeviceProtocol;
    friend class OcCaptureCard;
    friend class OcDeviceManager;
    OcDevice(OcDeviceInfo* DeviceInfo);
    OcResult CreateAndOpenStream(size_t ChannelID);
    OcDeviceInternalApi::Device *mDevice;
};