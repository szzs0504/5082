// OcSdkWrapper.cpp
// C interface wrapper implementation for OCT SDK

#include <cstring>
#include <cstdio>
#include <vector>
#include <string>

// Include OCT SDK headers
#include "OcDevice.h"
#include "OcDeviceInfo.h"
#include "OcDeviceDiscovery.h"
#include "OcDeviceEvent.h"
#include "OcStream.h"
#include "OcStreamBuffer.h"
#include "OcStreamImage.h"
#include "OcGenINodeMap.h"
#include "OcGenIInteger.h"
#include "OcGenIFloat.h"
#include "OcGenIEnumeration.h"
#include "OcGenICommand.h"
#include "OcGenIEnumEntry.h"
#include "OcGenINode.h"
#include "OcCaptureCard.h"
#include "OcCaptureCardDiscovery.h"
#include "OcCaptureCardInfo.h"
#include "OcCardInterface.h"
#include "OcResult.h"
#include "OcString.h"
#include "OcTypesLib.h"
#include "OcGigeDevice.h"
#include "OcU3VDevice.h"

// Include wrapper header
#include "OcSdkWrapper.h"

#pragma warning(disable: 4996)

//=============================================================================
// Helper Classes
//=============================================================================

// Handle types
enum HandleType {
    HANDLE_DISCOVERY,
    HANDLE_DEVICE_INFO,
    HANDLE_DEVICE,
    HANDLE_NODEMAP,
    HANDLE_STREAM,
    HANDLE_BUFFER,
    HANDLE_CAPTURE_CARD,
    HANDLE_CAPTURE_CARD_INFO
};

// Base class for all handles
struct HandleBase {
    HandleType type;
    HandleBase(HandleType t) : type(t) {}
    virtual ~HandleBase() {}
};

// Handle wrappers
struct DiscoveryHandle : public HandleBase {
    OcDeviceDiscovery* discovery;
    DiscoveryHandle() : HandleBase(HANDLE_DISCOVERY), discovery(nullptr) {}
    ~DiscoveryHandle() { delete discovery; }
};

struct DeviceInfoHandle : public HandleBase {
    OcDeviceInfo* info;
    DeviceInfoHandle() : HandleBase(HANDLE_DEVICE_INFO), info(nullptr) {}
    ~DeviceInfoHandle() { /* info is owned externally */ }
};

struct DeviceHandle : public HandleBase {
    OcDevice* device;
    DeviceHandle() : HandleBase(HANDLE_DEVICE), device(nullptr) {}
    ~DeviceHandle() { /* device is owned externally */ }
};

struct NodeMapHandle : public HandleBase {
    OcGenINodeMap* nodemap;
    NodeMapHandle() : HandleBase(HANDLE_NODEMAP), nodemap(nullptr) {}
    ~NodeMapHandle() { /* nodemap is owned by device */ }
};

struct StreamHandle : public HandleBase {
    OcStream* stream;
    StreamHandle() : HandleBase(HANDLE_STREAM), stream(nullptr) {}
    ~StreamHandle() { /* stream is owned by device */ }
};

struct BufferHandle : public HandleBase {
    OcStreamBuffer* buffer;
    BufferHandle() : HandleBase(HANDLE_BUFFER), buffer(nullptr) {}
    ~BufferHandle() { /* buffer managed by stream */ }
};

struct CaptureCardHandle : public HandleBase {
    OcCaptureCard* card;
    CaptureCardHandle() : HandleBase(HANDLE_CAPTURE_CARD), card(nullptr) {}
    ~CaptureCardHandle() { }
};

struct CaptureCardInfoHandle : public HandleBase {
    OcCaptureCardInfo* info;
    CaptureCardInfoHandle() : HandleBase(HANDLE_CAPTURE_CARD_INFO), info(nullptr) {}
    ~CaptureCardInfoHandle() { }
};

// Global last error buffer
static char g_lastError[512] = {0};

// Helper to set error
static void SetError(const char* msg) {
    if (msg) {
        strncpy(g_lastError, msg, sizeof(g_lastError) - 1);
        g_lastError[sizeof(g_lastError) - 1] = '\0';
    }
}

// Helper to convert OcResult to error code
static int OcResultToErrorCode(const OcResult& result) {
    if (result.IsOK()) return 0;

    OcResult::ERRORCODE err = result.GetErrorCode();
    switch (err) {
        case OcResult::OK: return 0;
        case OcResult::GENICAM_ERROR: return -1001;
        case OcResult::INVALID_PARAMETER: return -1002;
        case OcResult::REGISTER_RW_ERROR: return -1003;
        case OcResult::DRIVER_ERROR: return -1004;
        case OcResult::DEVICE_ERROR: return -1005;
        case OcResult::STREAM_ERROR: return -1006;
        case OcResult::STREAM_TIMEROUT: return -1007;
        case OcResult::CMDACK_TIMEROUT: return -1008;
        case OcResult::CONVER_ERROR: return -1009;
        case OcResult::CAPTURECARD_ERROR: return -1010;
        default: return -1;
    }
}

//=============================================================================
// Device Discovery Implementation
//=============================================================================

extern "C" {

OC_WRAPPER_API void* CreateDeviceDiscovery(int deviceType) {
    DiscoveryHandle* h = new DiscoveryHandle();

    OcDeviceDiscovery::DeviceType type;
    switch (deviceType) {
        case 1: type = OcDeviceDiscovery::Gige_Device; break;
        case 2: type = OcDeviceDiscovery::U3V_Device; break;
        default: type = OcDeviceDiscovery::ALL_Device; break;
    }

    h->discovery = new OcDeviceDiscovery(type);
    return h;
}

OC_WRAPPER_API void DestroyDeviceDiscovery(void* hDiscovery) {
    if (!hDiscovery) return;
    DiscoveryHandle* h = static_cast<DiscoveryHandle*>(hDiscovery);
    delete h;
}

OC_WRAPPER_API int DiscoveryFind(void* hDiscovery) {
    if (!hDiscovery) return -1;
    DiscoveryHandle* h = static_cast<DiscoveryHandle*>(hDiscovery);

    OcResult result = h->discovery->Find();
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return -1;
    }
    return (int)h->discovery->GetDeviceCount();
}

OC_WRAPPER_API int DiscoveryGetDeviceCount(void* hDiscovery) {
    if (!hDiscovery) return 0;
    DiscoveryHandle* h = static_cast<DiscoveryHandle*>(hDiscovery);
    return (int)h->discovery->GetDeviceCount();
}

OC_WRAPPER_API void* DiscoveryGetDeviceInfo(void* hDiscovery, int index) {
    if (!hDiscovery) return nullptr;
    DiscoveryHandle* h = static_cast<DiscoveryHandle*>(hDiscovery);

    size_t count = h->discovery->GetDeviceCount();
    if (index < 0 || (size_t)index >= count) return nullptr;

    OcDeviceInfo* info = h->discovery->GetDeviceInfo(index);
    if (!info) return nullptr;

    DeviceInfoHandle* infoHandle = new DeviceInfoHandle();
    infoHandle->info = info->CloneDeviceInfo();

    return infoHandle;
}

OC_WRAPPER_API int DiscoverySetCrossNetworkIPList(void* hDiscovery, const char* ipList) {
    if (!hDiscovery || !ipList) return -1;
    DiscoveryHandle* h = static_cast<DiscoveryHandle*>(hDiscovery);

    std::vector<OcString> ipVector;
    std::string s = ipList;
    size_t start = 0;
    while (start < s.size()) {
        size_t pos = s.find(';', start);
        if (pos == std::string::npos) pos = s.size();
        ipVector.push_back(OcString(s.substr(start, pos - start).c_str()));
        start = pos + 1;
    }

    OcResult result = h->discovery->SetCrossNetworkIPList(ipVector);
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return -1;
    }
    return 0;
}

OC_WRAPPER_API void DiscoveryClearAllDeviceList(void* hDiscovery) {
    if (!hDiscovery) return;
    DiscoveryHandle* h = static_cast<DiscoveryHandle*>(hDiscovery);
    h->discovery->ClearAllDeviceList();
}

OC_WRAPPER_API const char* GetSdkVersionString(void) {
    static char version[64] = "1.4";
    return version;
}

//=============================================================================
// Device Information Implementation
//=============================================================================

OC_WRAPPER_API int DeviceInfoGetType(void* hInfo) {
    if (!hInfo) return DEVICE_TYPE_UNKNOWN;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);

    switch (h->info->GetDeviceType()) {
        case OcDeviceInfo::U3VDevice: return DEVICE_TYPE_U3V;
        case OcDeviceInfo::GigeDevice: return DEVICE_TYPE_GIGE;
        default: return DEVICE_TYPE_UNKNOWN;
    }
}

OC_WRAPPER_API int DeviceInfoGetAccessMode(void* hInfo) {
    if (!hInfo) return ACCESS_MODE_UNKNOWN;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);

    switch (h->info->GetDeviceAccessMode()) {
        case OcDeviceInfo::Free: return ACCESS_MODE_FREE;
        case OcDeviceInfo::Control: return ACCESS_MODE_CONTROL;
        case OcDeviceInfo::Exclusive: return ACCESS_MODE_EXCLUSIVE;
        case OcDeviceInfo::ReadOnly: return ACCESS_MODE_READONLY;
        default: return ACCESS_MODE_UNKNOWN;
    }
}

OC_WRAPPER_API const char* DeviceInfoGetDevicePath(void* hInfo) {
    if (!hInfo) return "";
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    static std::string path;
    path = h->info->GetDevicePath().GetChar();
    return path.c_str();
}

OC_WRAPPER_API const char* DeviceInfoGetName(void* hInfo) {
    if (!hInfo) return "";
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    static std::string name;
    name = h->info->GetDeviceName().GetChar();
    return name.c_str();
}

OC_WRAPPER_API const char* DeviceInfoGetManufacturerName(void* hInfo) {
    if (!hInfo) return "";
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    static std::string name;
    name = h->info->GetManufacturerName().GetChar();
    return name.c_str();
}

OC_WRAPPER_API const char* DeviceInfoGetModelName(void* hInfo) {
    if (!hInfo) return "";
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    static std::string name;
    name = h->info->GetModelName().GetChar();
    return name.c_str();
}

OC_WRAPPER_API const char* DeviceInfoGetSerialNumber(void* hInfo) {
    if (!hInfo) return "";
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    static std::string sn;
    sn = h->info->GetSerialNumber().GetChar();
    return sn.c_str();
}

OC_WRAPPER_API const char* DeviceInfoGetDeviceVersion(void* hInfo) {
    if (!hInfo) return "";
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    static std::string ver;
    ver = h->info->GetDeviceVersion().GetChar();
    return ver.c_str();
}

OC_WRAPPER_API int DeviceInfoIsDriverInstalled(void* hInfo) {
    if (!hInfo) return 0;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    return h->info->IsInstallDriver() ? 1 : 0;
}

OC_WRAPPER_API int DeviceInfoIsCaptureCardDevice(void* hInfo) {
    if (!hInfo) return 0;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    return h->info->IsCaptureCardDevice() ? 1 : 0;
}

OC_WRAPPER_API int DeviceInfoIsCanConnect(void* hInfo) {
    if (!hInfo) return 0;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    return h->info->IsCanConnect() ? 1 : 0;
}

OC_WRAPPER_API void* DeviceInfoClone(void* hInfo) {
    if (!hInfo) return nullptr;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);

    DeviceInfoHandle* clone = new DeviceInfoHandle();
    clone->info = h->info->CloneDeviceInfo();
    return clone;
}

OC_WRAPPER_API void DestroyDeviceInfo(void* hInfo) {
    if (!hInfo) return;
    DeviceInfoHandle* h = static_cast<DeviceInfoHandle*>(hInfo);
    delete h;
}

//=============================================================================
// Device Operations Implementation
//=============================================================================

OC_WRAPPER_API void* CreateDevice(void* hInfo) {
    if (!hInfo) return nullptr;
    DeviceInfoHandle* infoHandle = static_cast<DeviceInfoHandle*>(hInfo);

    DeviceHandle* h = new DeviceHandle();
    h->device = OcDevice::CreateDevice(infoHandle->info);

    if (!h->device) {
        SetError("Failed to create device");
        delete h;
        return nullptr;
    }

    return h;
}

OC_WRAPPER_API int DeviceConnect(void* hDevice) {
    if (!hDevice) return -1;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);

    OcResult result = h->device->Connect();
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return OcResultToErrorCode(result);
    }
    return 0;
}

OC_WRAPPER_API void DeviceDisconnect(void* hDevice) {
    if (!hDevice) return;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);
    h->device->DisConnect();
}

OC_WRAPPER_API int DeviceIsConnected(void* hDevice) {
    if (!hDevice) return 0;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);
    return h->device->IsConnecting() ? 1 : 0;
}

OC_WRAPPER_API int DeviceGetType(void* hDevice) {
    if (!hDevice) return DEVICE_TYPE_UNKNOWN;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);

    switch (h->device->GetDeviceType()) {
        case OcDeviceInfo::U3VDevice: return DEVICE_TYPE_U3V;
        case OcDeviceInfo::GigeDevice: return DEVICE_TYPE_GIGE;
        default: return DEVICE_TYPE_UNKNOWN;
    }
}

OC_WRAPPER_API void DestroyDevice(void* hDevice) {
    if (!hDevice) return;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);
    delete h;
}

//=============================================================================
// NodeMap Operations Implementation
//=============================================================================

OC_WRAPPER_API void* DeviceGetNodeMap(void* hDevice) {
    if (!hDevice) return nullptr;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);

    NodeMapHandle* nmh = new NodeMapHandle();
    nmh->nodemap = h->device->GetNodeMap();
    return nmh;
}

OC_WRAPPER_API int NodeMapGetIntValue(void* hNodeMap, const char* name, int64_t* value) {
    if (!hNodeMap || !name || !value) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIInteger* node = h->nodemap->GetIntegerReg(name);
    if (!node) return -1;

    return node->GetValue(*value).IsOK() ? 0 : -1;
}

OC_WRAPPER_API int NodeMapSetIntValue(void* hNodeMap, const char* name, int64_t value) {
    if (!hNodeMap || !name) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIInteger* node = h->nodemap->GetIntegerReg(name);
    if (!node) return -1;

    OcResult result = node->SetValue(value);
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return OcResultToErrorCode(result);
    }
    return 0;
}

OC_WRAPPER_API int NodeMapGetIntRange(void* hNodeMap, const char* name,
                                       int64_t* minVal, int64_t* maxVal, int64_t* incVal) {
    if (!hNodeMap || !name) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIInteger* node = h->nodemap->GetIntegerReg(name);
    if (!node) return -1;

    if (minVal) *minVal = node->GetMin();
    if (maxVal) *maxVal = node->GetMax();
    if (incVal) *incVal = node->GetInc();
    return 0;
}

OC_WRAPPER_API int NodeMapGetFloatValue(void* hNodeMap, const char* name, double* value) {
    if (!hNodeMap || !name || !value) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIFloat* node = h->nodemap->GetFloatReg(name);
    if (!node) return -1;

    return node->GetValue(*value).IsOK() ? 0 : -1;
}

OC_WRAPPER_API int NodeMapSetFloatValue(void* hNodeMap, const char* name, double value) {
    if (!hNodeMap || !name) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIFloat* node = h->nodemap->GetFloatReg(name);
    if (!node) return -1;

    OcResult result = node->SetValue(value);
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return OcResultToErrorCode(result);
    }
    return 0;
}

OC_WRAPPER_API int NodeMapGetFloatRange(void* hNodeMap, const char* name,
                                         double* minVal, double* maxVal) {
    if (!hNodeMap || !name) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIFloat* node = h->nodemap->GetFloatReg(name);
    if (!node) return -1;

    if (minVal) *minVal = node->GetMin();
    if (maxVal) *maxVal = node->GetMax();
    return 0;
}

OC_WRAPPER_API int NodeMapGetEnumStr(void* hNodeMap, const char* name, char* buf, int bufSize) {
    if (!hNodeMap || !name || !buf || bufSize <= 0) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIEnumeration* node = h->nodemap->GetEnumReg(name);
    if (!node) return -1;

    OcString str;
    OcResult result = node->GetValue(str);
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return -1;
    }

    strncpy(buf, str.GetChar(), bufSize - 1);
    buf[bufSize - 1] = '\0';
    return 0;
}

OC_WRAPPER_API int NodeMapSetEnumStr(void* hNodeMap, const char* name, const char* value) {
    if (!hNodeMap || !name || !value) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIEnumeration* node = h->nodemap->GetEnumReg(name);
    if (!node) return -1;

    OcResult result = node->SetValue(OcString(value));
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return OcResultToErrorCode(result);
    }
    return 0;
}

OC_WRAPPER_API int NodeMapGetEnumEntryCount(void* hNodeMap, const char* name) {
    if (!hNodeMap || !name) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIEnumeration* node = h->nodemap->GetEnumReg(name);
    if (!node) return -1;

    return (int)node->GetEntryCount();
}

OC_WRAPPER_API int NodeMapGetEnumEntry(void* hNodeMap, const char* name,
                                        int index, char* buf, int bufSize) {
    if (!hNodeMap || !name || !buf || bufSize <= 0) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenIEnumeration* node = h->nodemap->GetEnumReg(name);
    if (!node) return -1;

    OcGenIEnumEntry* entry = node->GetEntry(index);
    if (!entry) return -1;

    OcString str = entry->ToString();
    strncpy(buf, str.GetChar(), bufSize - 1);
    buf[bufSize - 1] = '\0';
    return 0;
}

OC_WRAPPER_API int NodeMapExecuteCommand(void* hNodeMap, const char* name) {
    if (!hNodeMap || !name) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenICommand* cmd = h->nodemap->GetCommandReg(name);
    if (!cmd) return -1;

    OcResult result = cmd->Execute();
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return OcResultToErrorCode(result);
    }
    return 0;
}

OC_WRAPPER_API int NodeMapNodeExists(void* hNodeMap, const char* name) {
    if (!hNodeMap || !name) return 0;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenINode* node = h->nodemap->GetNode(name);
    return node ? 1 : 0;
}

OC_WRAPPER_API int NodeMapGetNodeType(void* hNodeMap, const char* name, char* buf, int bufSize) {
    if (!hNodeMap || !name || !buf || bufSize <= 0) return -1;
    NodeMapHandle* h = static_cast<NodeMapHandle*>(hNodeMap);

    OcGenINode* node = h->nodemap->GetNode(name);
    if (!node) return -1;

    OcString typeStr = node->ToString();
    strncpy(buf, typeStr.GetChar(), bufSize - 1);
    buf[bufSize - 1] = '\0';
    return 0;
}

//=============================================================================
// Stream Operations Implementation
//=============================================================================

OC_WRAPPER_API int DeviceNegotiatePacketSize(void* hDevice, uint32_t packetSize) {
    if (!hDevice) return -1;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);

    OcDeviceInfo::OcDeviceType devType = h->device->GetDeviceType();
    if (devType != OcDeviceInfo::GigeDevice) return -1;

    OcGigeDevice* gige = dynamic_cast<OcGigeDevice*>(h->device);
    if (!gige) return -1;

    OcResult result = gige->NegotiatePacketSize(packetSize, 0, OcString(), 0, 0);
    if (result.IsFail()) {
        SetError(result.GetDetailDescription().GetChar());
        return OcResultToErrorCode(result);
    }
    return 0;
}

OC_WRAPPER_API int DeviceCreateStream(void* hDevice) {
    if (!hDevice) return -1;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);

    OcDeviceInfo::OcDeviceType devType = h->device->GetDeviceType();

    if (devType == OcDeviceInfo::GigeDevice) {
        OcGigeDevice* gige = dynamic_cast<OcGigeDevice*>(h->device);
        if (!gige) return -1;

        OcResult result = gige->CreateAndOpenStream(0, OcString(), 0, 0, 128);
        if (result.IsFail()) {
            SetError(result.GetDetailDescription().GetChar());
            return OcResultToErrorCode(result);
        }
    } else if (devType == OcDeviceInfo::U3VDevice) {
        OcU3VDevice* u3v = dynamic_cast<OcU3VDevice*>(h->device);
        if (!u3v) return -1;

        OcResult result = u3v->CreateAndOpenStream();
        if (result.IsFail()) {
            SetError(result.GetDetailDescription().GetChar());
            return OcResultToErrorCode(result);
        }
    } else {
        return -1;
    }

    return 0;
}

OC_WRAPPER_API void* DeviceGetStream(void* hDevice) {
    if (!hDevice) return nullptr;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);

    StreamHandle* sh = new StreamHandle();
    sh->stream = h->device->GetStream(0);

    if (!sh->stream) {
        delete sh;
        return nullptr;
    }

    return sh;
}

OC_WRAPPER_API void DeviceCloseStream(void* hDevice) {
    if (!hDevice) return;
    DeviceHandle* h = static_cast<DeviceHandle*>(hDevice);
    h->device->CloseAndFreeStream();
}

OC_WRAPPER_API int StreamRetrieveBuffer(void* hStream, void** buf, int timeout_ms) {
    if (!hStream || !buf) return -1;
    StreamHandle* h = static_cast<StreamHandle*>(hStream);

    OcStreamBuffer* buffer = nullptr;
    OcResult result = h->stream->RetrieveBuffer(&buffer, timeout_ms);

    if (result.IsFail()) {
        int err = OcResultToErrorCode(result);
        if (err == -1007) {
            return -1;
        }
        SetError(result.GetDetailDescription().GetChar());
        return err;
    }

    if (!buffer) return -1;

    BufferHandle* bh = new BufferHandle();
    bh->buffer = buffer;

    *buf = bh;
    return 0;
}

OC_WRAPPER_API int StreamQueueBuffer(void* hStream, void* buf) {
    if (!hStream) return -1;
    StreamHandle* h = static_cast<StreamHandle*>(hStream);

    if (buf) {
        BufferHandle* bh = static_cast<BufferHandle*>(buf);
        h->stream->QueueBuffer(bh->buffer);
    }

    return 0;
}

OC_WRAPPER_API int StreamSetRetrieveMode(void* hStream, int mode) {
    if (!hStream) return -1;
    StreamHandle* h = static_cast<StreamHandle*>(hStream);

    OcStream::RetrieveBufferMode m;
    switch (mode) {
        case 1: m = OcStream::LATEST_MODE; break;
        case 2: m = OcStream::DELETECACHE_MODE; break;
        default: m = OcStream::SEQUENTIAL_MODE; break;
    }

    OcResult result = h->stream->SetRetrieveBufferMode(m);
    return result.IsOK() ? 0 : -1;
}

OC_WRAPPER_API void StreamGetStats(void* hStream, double* fps, uint64_t* frameCount,
                                    uint64_t* errorFrameCount, double* bandwidth) {
    if (!hStream) return;
    StreamHandle* h = static_cast<StreamHandle*>(hStream);

    if (fps) *fps = h->stream->GetStreamFrameRate();
    if (frameCount) *frameCount = h->stream->GetStreamFrameCounter();
    if (errorFrameCount) *errorFrameCount = h->stream->GetStreamErrorFrameCounter();
    if (bandwidth) *bandwidth = h->stream->GetStreamBandwidth();
}

OC_WRAPPER_API int StreamIsOpen(void* hStream) {
    if (!hStream) return 0;
    StreamHandle* h = static_cast<StreamHandle*>(hStream);
    return h->stream->IsOpen() ? 1 : 0;
}

OC_WRAPPER_API int StreamGetChannelID(void* hStream) {
    if (!hStream) return -1;
    StreamHandle* h = static_cast<StreamHandle*>(hStream);
    return (int)h->stream->GetChannelID();
}

//=============================================================================
// Buffer Operations Implementation
//=============================================================================

OC_WRAPPER_API int BufferGetPayloadType(void* hBuffer) {
    if (!hBuffer) return 0xFFFF;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return 0xFFFF;
    return (int)h->buffer->GetPayloadType();
}

OC_WRAPPER_API uint64_t BufferGetBlockID(void* hBuffer) {
    if (!hBuffer) return 0;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return 0;
    return h->buffer->GetBlockID();
}

OC_WRAPPER_API int BufferGetWidth(void* hBuffer) {
    if (!hBuffer) return 0;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return 0;

    OcStreamImage* img = static_cast<OcStreamImage*>(h->buffer);
    if (!img) return 0;

    return (int)img->GetWidth();
}

OC_WRAPPER_API int BufferGetHeight(void* hBuffer) {
    if (!hBuffer) return 0;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return 0;

    OcStreamImage* img = static_cast<OcStreamImage*>(h->buffer);
    if (!img) return 0;

    return (int)img->GetHeight();
}

OC_WRAPPER_API int BufferGetSize(void* hBuffer) {
    if (!hBuffer) return 0;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return 0;
    return (int)h->buffer->GetSize();
}

OC_WRAPPER_API const uint8_t* BufferGetData(void* hBuffer) {
    if (!hBuffer) return nullptr;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return nullptr;
    OcStreamImage* img = static_cast<OcStreamImage*>(h->buffer);
    if (!img) return nullptr;
    return img->GetPayloadData();
}

OC_WRAPPER_API void* BufferClone(void* hBuffer) {
    if (!hBuffer) return nullptr;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    if (!h->buffer) return nullptr;

    OcStreamBuffer* cloned = h->buffer->Clone();
    if (!cloned) return nullptr;

    BufferHandle* newHandle = new BufferHandle();
    newHandle->buffer = cloned;
    return newHandle;
}

OC_WRAPPER_API void DestroyBuffer(void* hBuffer) {
    if (!hBuffer) return;
    BufferHandle* h = static_cast<BufferHandle*>(hBuffer);
    delete h;
}

//=============================================================================
// Capture Card Operations
//=============================================================================

OC_WRAPPER_API int FindCaptureCards(void) {
    OcCaptureCardDiscovery discovery;
    discovery.FindCaptureCard();
    return (int)discovery.GetCaptureCardCount();
}

OC_WRAPPER_API int GetCaptureCardCount(void) {
    OcCaptureCardDiscovery discovery;
    discovery.FindCaptureCard();
    return (int)discovery.GetCaptureCardCount();
}

OC_WRAPPER_API void* GetCaptureCardInfo(int index) {
    OcCaptureCardDiscovery discovery;
    discovery.FindCaptureCard();

    size_t count = discovery.GetCaptureCardCount();
    if (index < 0 || (size_t)index >= count) return nullptr;

    OcCaptureCardInfo* info = discovery.GetCaptureCardInfo(index);
    if (!info) return nullptr;

    CaptureCardInfoHandle* h = new CaptureCardInfoHandle();
    h->info = info;

    return h;
}

OC_WRAPPER_API void* CreateCaptureCardControl(void* cardInfo) {
    if (!cardInfo) return nullptr;
    CaptureCardInfoHandle* h = static_cast<CaptureCardInfoHandle*>(cardInfo);

    CaptureCardHandle* handle = new CaptureCardHandle();
    handle->card = OcCaptureCard::CreateCaptureCardControl(h->info);

    if (!handle->card) {
        delete handle;
        return nullptr;
    }

    return handle;
}

OC_WRAPPER_API void DestroyCaptureCardControl(void* hCard) {
    if (!hCard) return;
    CaptureCardHandle* h = static_cast<CaptureCardHandle*>(hCard);
    if (h->card) {
        OcCaptureCard::DeleteCaptureCard(h->card);
    }
    delete h;
}

OC_WRAPPER_API int CaptureCardGetDeviceList(void* hCard, void** deviceList, int maxCount) {
    if (!hCard || !deviceList) return 0;
    CaptureCardHandle* h = static_cast<CaptureCardHandle*>(hCard);

    std::vector<OcDeviceInfo*> list;
    h->card->GetDeviceInfoList(list);

    int count = (int)list.size();
    if (count > maxCount) count = maxCount;

    for (int i = 0; i < count; i++) {
        DeviceInfoHandle* infoHandle = new DeviceInfoHandle();
        infoHandle->info = list[i];
        deviceList[i] = infoHandle;
    }

    return count;
}

OC_WRAPPER_API void* CreateDeviceFromCaptureCard(void* hCard, void* deviceInfo) {
    if (!hCard || !deviceInfo) return nullptr;
    CaptureCardHandle* h = static_cast<CaptureCardHandle*>(hCard);
    DeviceInfoHandle* infoHandle = static_cast<DeviceInfoHandle*>(deviceInfo);

    DeviceHandle* devHandle = new DeviceHandle();
    devHandle->device = h->card->CreateDevice(infoHandle->info);

    if (!devHandle->device) {
        delete devHandle;
        return nullptr;
    }

    return devHandle;
}

//=============================================================================
// Error Handling Implementation
//=============================================================================

OC_WRAPPER_API const char* GetLastErrorString(void) {
    return g_lastError;
}

OC_WRAPPER_API const char* GetErrorCodeString(int errorCode) {
    static const char* errors[] = {
        "OK",
        "GENICAM_ERROR",
        "INVALID_PARAMETER",
        "REGISTER_RW_ERROR",
        "DRIVER_ERROR",
        "DEVICE_ERROR",
        "STREAM_ERROR",
        "STREAM_TIMEOUT",
        "CMDACK_TIMEOUT",
        "CONVER_ERROR",
        "CAPTURECARD_ERROR",
        "UNKNOWN_ERROR"
    };

    int index = -errorCode + 1;
    if (index < 0) index = 11;
    if (index > 11) index = 11;

    return errors[index];
}

} // extern "C"
