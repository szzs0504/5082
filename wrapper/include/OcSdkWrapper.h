#pragma once

// OcSdkWrapper.h
// C interface wrapper for OCT SDK
// Designed for Python ctypes binding

// Clear any previous definitions to avoid conflicts
#ifdef OC_WRAPPER_API
#undef OC_WRAPPER_API
#endif

// Define export macro
#ifdef OcSdkWrapper_EXPORTS
#define OC_WRAPPER_API __declspec(dllexport)
#else
#define OC_WRAPPER_API __declspec(dllimport)
#endif

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

//=============================================================================
// Device Discovery
//=============================================================================

// Create device discovery instance
// deviceType: 0=ALL, 1=Gige, 2=U3V
// Returns: discovery handle, NULL on failure
OC_WRAPPER_API void* CreateDeviceDiscovery(int deviceType);

// Destroy device discovery instance
OC_WRAPPER_API void DestroyDeviceDiscovery(void* hDiscovery);

// Perform device discovery (scan for devices)
// Returns: number of devices found, -1 on error
OC_WRAPPER_API int DiscoveryFind(void* hDiscovery);

// Get number of devices discovered
OC_WRAPPER_API int DiscoveryGetDeviceCount(void* hDiscovery);

// Get device info by index
// Returns: device info handle, NULL if index out of range
OC_WRAPPER_API void* DiscoveryGetDeviceInfo(void* hDiscovery, int index);

// Set cross-network IP list for discovery
// ipList: array of IP strings separated by semicolon
// Returns: 0 on success, -1 on error
OC_WRAPPER_API int DiscoverySetCrossNetworkIPList(void* hDiscovery, const char* ipList);

// Clear all discovered devices
OC_WRAPPER_API void DiscoveryClearAllDeviceList(void* hDiscovery);

// Get SDK version
OC_WRAPPER_API const char* GetSdkVersionString(void);

//=============================================================================
// Device Information
//=============================================================================

// Device type
typedef enum {
    DEVICE_TYPE_U3V = 0,
    DEVICE_TYPE_GIGE = 1,
    DEVICE_TYPE_UNKNOWN = 2
} DeviceType;

// Access mode
typedef enum {
    ACCESS_MODE_UNKNOWN = 0,
    ACCESS_MODE_FREE = 1,
    ACCESS_MODE_CONTROL = 2,
    ACCESS_MODE_EXCLUSIVE = 3,
    ACCESS_MODE_READONLY = 4
} AccessMode;

// Get device type
OC_WRAPPER_API int DeviceInfoGetType(void* hInfo);

// Get device access mode
OC_WRAPPER_API int DeviceInfoGetAccessMode(void* hInfo);

// Get device path
OC_WRAPPER_API const char* DeviceInfoGetDevicePath(void* hInfo);

// Get device name
OC_WRAPPER_API const char* DeviceInfoGetName(void* hInfo);

// Get manufacturer name
OC_WRAPPER_API const char* DeviceInfoGetManufacturerName(void* hInfo);

// Get model name
OC_WRAPPER_API const char* DeviceInfoGetModelName(void* hInfo);

// Get serial number
OC_WRAPPER_API const char* DeviceInfoGetSerialNumber(void* hInfo);

// Get device version
OC_WRAPPER_API const char* DeviceInfoGetDeviceVersion(void* hInfo);

// Check if driver is installed
OC_WRAPPER_API int DeviceInfoIsDriverInstalled(void* hInfo);

// Check if device is from capture card
OC_WRAPPER_API int DeviceInfoIsCaptureCardDevice(void* hInfo);

// Check if device can connect
OC_WRAPPER_API int DeviceInfoIsCanConnect(void* hInfo);

// Clone device info (caller responsible for freeing)
OC_WRAPPER_API void* DeviceInfoClone(void* hInfo);

// Destroy device info
OC_WRAPPER_API void DestroyDeviceInfo(void* hInfo);

//=============================================================================
// Device Operations
//=============================================================================

// Create device from device info
// Returns: device handle, NULL on failure
OC_WRAPPER_API void* CreateDevice(void* hInfo);

// Connect to device
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int DeviceConnect(void* hDevice);

// Disconnect from device
OC_WRAPPER_API void DeviceDisconnect(void* hDevice);

// Check if device is connected
// Returns: 1 if connected, 0 otherwise
OC_WRAPPER_API int DeviceIsConnected(void* hDevice);

// Get device type
OC_WRAPPER_API int DeviceGetType(void* hDevice);

// Destroy device instance
OC_WRAPPER_API void DestroyDevice(void* hDevice);

//=============================================================================
// NodeMap Operations (GenICam parameter access)
//=============================================================================

// Get device node map handle
OC_WRAPPER_API void* DeviceGetNodeMap(void* hDevice);

// Get integer value
// Returns: 0 on success, -1 if node not found
OC_WRAPPER_API int NodeMapGetIntValue(void* hNodeMap, const char* name, int64_t* value);

// Set integer value
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int NodeMapSetIntValue(void* hNodeMap, const char* name, int64_t value);

// Get integer range (min, max, inc)
// Returns: 0 on success, -1 if node not found
OC_WRAPPER_API int NodeMapGetIntRange(void* hNodeMap, const char* name,
                                       int64_t* minVal, int64_t* maxVal, int64_t* incVal);

// Get float value
// Returns: 0 on success, -1 if node not found
OC_WRAPPER_API int NodeMapGetFloatValue(void* hNodeMap, const char* name, double* value);

// Set float value
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int NodeMapSetFloatValue(void* hNodeMap, const char* name, double value);

// Get float range
// Returns: 0 on success, -1 if node not found
OC_WRAPPER_API int NodeMapGetFloatRange(void* hNodeMap, const char* name,
                                         double* minVal, double* maxVal);

// Get enumeration symbolic value as string
// buf: output buffer
// bufSize: size of output buffer
// Returns: 0 on success, -1 if node not found
OC_WRAPPER_API int NodeMapGetEnumStr(void* hNodeMap, const char* name, char* buf, int bufSize);

// Set enumeration value by symbolic string
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int NodeMapSetEnumStr(void* hNodeMap, const char* name, const char* value);

// Get enumeration entry count
// Returns: number of entries, -1 on error
OC_WRAPPER_API int NodeMapGetEnumEntryCount(void* hNodeMap, const char* name);

// Get enumeration entry by index
// buf: output buffer for entry name
// bufSize: size of output buffer
// Returns: 0 on success, -1 if not found
OC_WRAPPER_API int NodeMapGetEnumEntry(void* hNodeMap, const char* name,
                                        int index, char* buf, int bufSize);

// Execute command (e.g., AcquisitionStart, AcquisitionStop)
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int NodeMapExecuteCommand(void* hNodeMap, const char* name);

// Check if node exists
// Returns: 1 if exists, 0 if not
OC_WRAPPER_API int NodeMapNodeExists(void* hNodeMap, const char* name);

// Get node type as string ("Integer", "Float", "Enumeration", "Command", etc.)
// Returns: 0 on success, -1 if not found
OC_WRAPPER_API int NodeMapGetNodeType(void* hNodeMap, const char* name, char* buf, int bufSize);

//=============================================================================
// Stream Operations
//=============================================================================

// Create and open stream channel
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int DeviceCreateStream(void* hDevice);

// Negotiate packet size for GigE devices
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int DeviceNegotiatePacketSize(void* hDevice, uint32_t packetSize);

// Get stream handle
// Returns: stream handle, NULL if stream not open
OC_WRAPPER_API void* DeviceGetStream(void* hDevice);

// Close and free stream
OC_WRAPPER_API void DeviceCloseStream(void* hDevice);

// Retrieve buffer from stream (blocking)
// buf: output buffer pointer
// timeout_ms: timeout in milliseconds, -1 for infinite
// Returns: 0 on success, -1 on timeout, error code on failure
OC_WRAPPER_API int StreamRetrieveBuffer(void* hStream, void** buf, int timeout_ms);

// Queue buffer back to stream
// Returns: 0 on success, error code on failure
OC_WRAPPER_API int StreamQueueBuffer(void* hStream, void* buf);

// Set retrieve buffer mode
// mode: 0=SEQUENTIAL, 1=LATEST, 2=DELETECACHE
OC_WRAPPER_API int StreamSetRetrieveMode(void* hStream, int mode);

// Get stream statistics
OC_WRAPPER_API void StreamGetStats(void* hStream, double* fps, uint64_t* frameCount,
                                    uint64_t* errorFrameCount, double* bandwidth);

// Check if stream is open
// Returns: 1 if open, 0 otherwise
OC_WRAPPER_API int StreamIsOpen(void* hStream);

// Get stream channel ID
// Returns: channel ID, -1 on error
OC_WRAPPER_API int StreamGetChannelID(void* hStream);

//=============================================================================
// Buffer Operations
//=============================================================================

// Get buffer payload type
// Returns: 0=Image, 0xFFFF=Unknown
OC_WRAPPER_API int BufferGetPayloadType(void* hBuffer);

// Get block ID
OC_WRAPPER_API uint64_t BufferGetBlockID(void* hBuffer);

// Get image width
OC_WRAPPER_API int BufferGetWidth(void* hBuffer);

// Get image height
OC_WRAPPER_API int BufferGetHeight(void* hBuffer);

// Get image size in bytes
OC_WRAPPER_API int BufferGetSize(void* hBuffer);

// Get image data pointer
// Returns: pointer to raw image data
OC_WRAPPER_API const uint8_t* BufferGetData(void* hBuffer);

// Clone buffer (caller responsible for freeing)
// Returns: new buffer handle
OC_WRAPPER_API void* BufferClone(void* hBuffer);

// Destroy buffer
OC_WRAPPER_API void DestroyBuffer(void* hBuffer);

//=============================================================================
// Capture Card Operations (optional)
//=============================================================================

// Find capture cards in system
// Returns: number of cards found
OC_WRAPPER_API int FindCaptureCards(void);

// Get number of capture cards
OC_WRAPPER_API int GetCaptureCardCount(void);

// Get capture card info by index
OC_WRAPPER_API void* GetCaptureCardInfo(int index);

// Create capture card control (occupy card)
// Returns: capture card handle, NULL on failure
OC_WRAPPER_API void* CreateCaptureCardControl(void* cardInfo);

// Destroy capture card control
OC_WRAPPER_API void DestroyCaptureCardControl(void* hCard);

// Get device list from capture card
// Returns: number of devices
OC_WRAPPER_API int CaptureCardGetDeviceList(void* hCard, void** deviceList, int maxCount);

// Create device from capture card
OC_WRAPPER_API void* CreateDeviceFromCaptureCard(void* hCard, void* deviceInfo);

//=============================================================================
// Error Handling
//=============================================================================

// Get last error description
OC_WRAPPER_API const char* GetLastErrorString(void);

// Get error code string
OC_WRAPPER_API const char* GetErrorCodeString(int errorCode);

#ifdef __cplusplus
}
#endif
