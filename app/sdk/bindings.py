# bindings.py
# ctypes bindings for OcSdkWrapper.dll

import os
import sys
import ctypes
from ctypes import *
from enum import Enum

# Suppress RoceDrv DLL logging output (written to stderr by log4cpp inside the DLL)
# Do this BEFORE loading the DLL so the suppression takes effect for all future stderr writes
if not os.environ.get("CAPTURE_SHOW_DLL_LOGS"):
    # Save original stderr
    _original_stderr = sys.stderr
    # Redirect stderr to null file (silences RoceDrv, log4cpp messages from DLL)
    sys.stderr = open(os.devnull, 'w')

# DLL path - DLL is in wrapper\x64\Release or app directory
_WRAPPER_DIR = os.path.dirname(os.path.dirname(__file__))  # app/sdk -> app
_WRAPPER_DLL = os.path.join(_WRAPPER_DIR, 'wrapper', 'x64', 'Release', 'OcSdkWrapper.dll')
_APP_DLL = os.path.join(_WRAPPER_DIR, 'OcSdkWrapper.dll')

# Use wrapper DLL if it exists, otherwise use app DLL
if os.path.exists(_WRAPPER_DLL):
    _DLL_PATH = _WRAPPER_DLL
    _DLL_DIR = os.path.dirname(_WRAPPER_DLL)
else:
    _DLL_PATH = _APP_DLL
    _DLL_DIR = _WRAPPER_DIR

# Add DLL directory to PATH for dependency resolution
if hasattr(os, 'add_dll_directory'):
    os.add_dll_directory(_DLL_DIR)

# Load DLL
try:
    _dll = CDLL(_DLL_PATH)
except OSError as e:
    # Restore stderr before raising error
    if not os.environ.get("CAPTURE_SHOW_DLL_LOGS"):
        sys.stderr.close()
        sys.stderr = _original_stderr
    raise RuntimeError(f"Failed to load OcSdkWrapper.dll: {e}\n"
                       f"Expected path: {_DLL_PATH}\n"
                       f"Current dir: {os.getcwd()}\n"
                       f"DLL exists: {os.path.exists(_DLL_PATH)}")


#=============================================================================
# Type Definitions
#=============================================================================

# Handle types
c_handle = c_void_p

# Device type enum
class DeviceType(Enum):
    U3V = 0
    GIGE = 1
    UNKNOWN = 2

# Access mode enum
class AccessMode(Enum):
    UNKNOWN = 0
    FREE = 1
    CONTROL = 2
    EXCLUSIVE = 3
    READONLY = 4


#=============================================================================
# Function Prototypes - Device Discovery
#=============================================================================

CreateDeviceDiscovery = _dll.CreateDeviceDiscovery
CreateDeviceDiscovery.argtypes = [c_int]
CreateDeviceDiscovery.restype = c_handle

DestroyDeviceDiscovery = _dll.DestroyDeviceDiscovery
DestroyDeviceDiscovery.argtypes = [c_handle]
DestroyDeviceDiscovery.restype = None

DiscoveryFind = _dll.DiscoveryFind
DiscoveryFind.argtypes = [c_handle]
DiscoveryFind.restype = c_int

DiscoveryGetDeviceCount = _dll.DiscoveryGetDeviceCount
DiscoveryGetDeviceCount.argtypes = [c_handle]
DiscoveryGetDeviceCount.restype = c_int

DiscoveryGetDeviceInfo = _dll.DiscoveryGetDeviceInfo
DiscoveryGetDeviceInfo.argtypes = [c_handle, c_int]
DiscoveryGetDeviceInfo.restype = c_handle

DiscoverySetCrossNetworkIPList = _dll.DiscoverySetCrossNetworkIPList
DiscoverySetCrossNetworkIPList.argtypes = [c_handle, c_char_p]
DiscoverySetCrossNetworkIPList.restype = c_int

DiscoveryClearAllDeviceList = _dll.DiscoveryClearAllDeviceList
DiscoveryClearAllDeviceList.argtypes = [c_handle]
DiscoveryClearAllDeviceList.restype = None

GetSdkVersionString = _dll.GetSdkVersionString
GetSdkVersionString.argtypes = []
GetSdkVersionString.restype = c_char_p


#=============================================================================
# Function Prototypes - Device Information
#=============================================================================

DeviceInfoGetType = _dll.DeviceInfoGetType
DeviceInfoGetType.argtypes = [c_handle]
DeviceInfoGetType.restype = c_int

DeviceInfoGetAccessMode = _dll.DeviceInfoGetAccessMode
DeviceInfoGetAccessMode.argtypes = [c_handle]
DeviceInfoGetAccessMode.restype = c_int

DeviceInfoGetDevicePath = _dll.DeviceInfoGetDevicePath
DeviceInfoGetDevicePath.argtypes = [c_handle]
DeviceInfoGetDevicePath.restype = c_char_p

DeviceInfoGetName = _dll.DeviceInfoGetName
DeviceInfoGetName.argtypes = [c_handle]
DeviceInfoGetName.restype = c_char_p

DeviceInfoGetManufacturerName = _dll.DeviceInfoGetManufacturerName
DeviceInfoGetManufacturerName.argtypes = [c_handle]
DeviceInfoGetManufacturerName.restype = c_char_p

DeviceInfoGetModelName = _dll.DeviceInfoGetModelName
DeviceInfoGetModelName.argtypes = [c_handle]
DeviceInfoGetModelName.restype = c_char_p

DeviceInfoGetSerialNumber = _dll.DeviceInfoGetSerialNumber
DeviceInfoGetSerialNumber.argtypes = [c_handle]
DeviceInfoGetSerialNumber.restype = c_char_p

DeviceInfoGetDeviceVersion = _dll.DeviceInfoGetDeviceVersion
DeviceInfoGetDeviceVersion.argtypes = [c_handle]
DeviceInfoGetDeviceVersion.restype = c_char_p

DeviceInfoIsDriverInstalled = _dll.DeviceInfoIsDriverInstalled
DeviceInfoIsDriverInstalled.argtypes = [c_handle]
DeviceInfoIsDriverInstalled.restype = c_int

DeviceInfoIsCaptureCardDevice = _dll.DeviceInfoIsCaptureCardDevice
DeviceInfoIsCaptureCardDevice.argtypes = [c_handle]
DeviceInfoIsCaptureCardDevice.restype = c_int

DeviceInfoIsCanConnect = _dll.DeviceInfoIsCanConnect
DeviceInfoIsCanConnect.argtypes = [c_handle]
DeviceInfoIsCanConnect.restype = c_int

DeviceInfoClone = _dll.DeviceInfoClone
DeviceInfoClone.argtypes = [c_handle]
DeviceInfoClone.restype = c_handle

DestroyDeviceInfo = _dll.DestroyDeviceInfo
DestroyDeviceInfo.argtypes = [c_handle]
DestroyDeviceInfo.restype = None


#=============================================================================
# Function Prototypes - Device Operations
#=============================================================================

CreateDevice = _dll.CreateDevice
CreateDevice.argtypes = [c_handle]
CreateDevice.restype = c_handle

DeviceConnect = _dll.DeviceConnect
DeviceConnect.argtypes = [c_handle]
DeviceConnect.restype = c_int

DeviceDisconnect = _dll.DeviceDisconnect
DeviceDisconnect.argtypes = [c_handle]
DeviceDisconnect.restype = None

DeviceIsConnected = _dll.DeviceIsConnected
DeviceIsConnected.argtypes = [c_handle]
DeviceIsConnected.restype = c_int

DeviceGetType = _dll.DeviceGetType
DeviceGetType.argtypes = [c_handle]
DeviceGetType.restype = c_int

DestroyDevice = _dll.DestroyDevice
DestroyDevice.argtypes = [c_handle]
DestroyDevice.restype = None


#=============================================================================
# Function Prototypes - NodeMap Operations
#=============================================================================

DeviceGetNodeMap = _dll.DeviceGetNodeMap
DeviceGetNodeMap.argtypes = [c_handle]
DeviceGetNodeMap.restype = c_handle

NodeMapGetIntValue = _dll.NodeMapGetIntValue
NodeMapGetIntValue.argtypes = [c_handle, c_char_p, POINTER(c_int64)]
NodeMapGetIntValue.restype = c_int

NodeMapSetIntValue = _dll.NodeMapSetIntValue
NodeMapSetIntValue.argtypes = [c_handle, c_char_p, c_int64]
NodeMapSetIntValue.restype = c_int

NodeMapGetIntRange = _dll.NodeMapGetIntRange
NodeMapGetIntRange.argtypes = [c_handle, c_char_p, POINTER(c_int64), POINTER(c_int64), POINTER(c_int64)]
NodeMapGetIntRange.restype = c_int

NodeMapGetFloatValue = _dll.NodeMapGetFloatValue
NodeMapGetFloatValue.argtypes = [c_handle, c_char_p, POINTER(c_double)]
NodeMapGetFloatValue.restype = c_int

NodeMapSetFloatValue = _dll.NodeMapSetFloatValue
NodeMapSetFloatValue.argtypes = [c_handle, c_char_p, c_double]
NodeMapSetFloatValue.restype = c_int

NodeMapGetFloatRange = _dll.NodeMapGetFloatRange
NodeMapGetFloatRange.argtypes = [c_handle, c_char_p, POINTER(c_double), POINTER(c_double)]
NodeMapGetFloatRange.restype = c_int

NodeMapGetEnumStr = _dll.NodeMapGetEnumStr
NodeMapGetEnumStr.argtypes = [c_handle, c_char_p, c_char_p, c_int]
NodeMapGetEnumStr.restype = c_int

NodeMapSetEnumStr = _dll.NodeMapSetEnumStr
NodeMapSetEnumStr.argtypes = [c_handle, c_char_p, c_char_p]
NodeMapSetEnumStr.restype = c_int

NodeMapGetEnumEntryCount = _dll.NodeMapGetEnumEntryCount
NodeMapGetEnumEntryCount.argtypes = [c_handle, c_char_p]
NodeMapGetEnumEntryCount.restype = c_int

NodeMapGetEnumEntry = _dll.NodeMapGetEnumEntry
NodeMapGetEnumEntry.argtypes = [c_handle, c_char_p, c_int, c_char_p, c_int]
NodeMapGetEnumEntry.restype = c_int

NodeMapExecuteCommand = _dll.NodeMapExecuteCommand
NodeMapExecuteCommand.argtypes = [c_handle, c_char_p]
NodeMapExecuteCommand.restype = c_int

NodeMapNodeExists = _dll.NodeMapNodeExists
NodeMapNodeExists.argtypes = [c_handle, c_char_p]
NodeMapNodeExists.restype = c_int

NodeMapGetNodeType = _dll.NodeMapGetNodeType
NodeMapGetNodeType.argtypes = [c_handle, c_char_p, c_char_p, c_int]
NodeMapGetNodeType.restype = c_int


#=============================================================================
# Function Prototypes - Stream Operations
#=============================================================================

DeviceCreateStream = _dll.DeviceCreateStream
DeviceCreateStream.argtypes = [c_handle]
DeviceCreateStream.restype = c_int

DeviceNegotiatePacketSize = _dll.DeviceNegotiatePacketSize
DeviceNegotiatePacketSize.argtypes = [c_handle, c_uint32]
DeviceNegotiatePacketSize.restype = c_int

DeviceGetStream = _dll.DeviceGetStream
DeviceGetStream.argtypes = [c_handle]
DeviceGetStream.restype = c_handle

DeviceCloseStream = _dll.DeviceCloseStream
DeviceCloseStream.argtypes = [c_handle]
DeviceCloseStream.restype = None

StreamRetrieveBuffer = _dll.StreamRetrieveBuffer
StreamRetrieveBuffer.argtypes = [c_handle, POINTER(c_handle), c_int]
StreamRetrieveBuffer.restype = c_int

StreamQueueBuffer = _dll.StreamQueueBuffer
StreamQueueBuffer.argtypes = [c_handle, c_handle]
StreamQueueBuffer.restype = c_int

StreamSetRetrieveMode = _dll.StreamSetRetrieveMode
StreamSetRetrieveMode.argtypes = [c_handle, c_int]
StreamSetRetrieveMode.restype = c_int

StreamGetStats = _dll.StreamGetStats
StreamGetStats.argtypes = [c_handle, POINTER(c_double), POINTER(c_uint64), POINTER(c_uint64), POINTER(c_double)]
StreamGetStats.restype = None

StreamIsOpen = _dll.StreamIsOpen
StreamIsOpen.argtypes = [c_handle]
StreamIsOpen.restype = c_int

StreamGetChannelID = _dll.StreamGetChannelID
StreamGetChannelID.argtypes = [c_handle]
StreamGetChannelID.restype = c_int


#=============================================================================
# Function Prototypes - Buffer Operations
#=============================================================================

BufferGetPayloadType = _dll.BufferGetPayloadType
BufferGetPayloadType.argtypes = [c_handle]
BufferGetPayloadType.restype = c_int

BufferGetBlockID = _dll.BufferGetBlockID
BufferGetBlockID.argtypes = [c_handle]
BufferGetBlockID.restype = c_uint64

BufferGetWidth = _dll.BufferGetWidth
BufferGetWidth.argtypes = [c_handle]
BufferGetWidth.restype = c_int

BufferGetHeight = _dll.BufferGetHeight
BufferGetHeight.argtypes = [c_handle]
BufferGetHeight.restype = c_int

BufferGetSize = _dll.BufferGetSize
BufferGetSize.argtypes = [c_handle]
BufferGetSize.restype = c_int

BufferGetData = _dll.BufferGetData
BufferGetData.argtypes = [c_handle]
BufferGetData.restype = POINTER(c_uint8)

BufferClone = _dll.BufferClone
BufferClone.argtypes = [c_handle]
BufferClone.restype = c_handle

DestroyBuffer = _dll.DestroyBuffer
DestroyBuffer.argtypes = [c_handle]
DestroyBuffer.restype = None


#=============================================================================
# Function Prototypes - Error Handling
#=============================================================================

GetLastErrorString = _dll.GetLastErrorString
GetLastErrorString.argtypes = []
GetLastErrorString.restype = c_char_p

GetErrorCodeString = _dll.GetErrorCodeString
GetErrorCodeString.argtypes = [c_int]
GetErrorCodeString.restype = c_char_p


#=============================================================================
# Helper Functions
#=============================================================================

def to_bytes(s):
    """Convert string to bytes for ctypes calls"""
    if isinstance(s, bytes):
        return s
    return s.encode('utf-8') if s else None


def from_bytes(b):
    """Convert bytes to string from ctypes calls"""
    if b is None:
        return ""
    if isinstance(b, int):
        return b
    return b.decode('utf-8') if isinstance(b, bytes) else b


def get_enum_entries(nodemap_handle, node_name):
    """Get all entries of an enumeration node"""
    count = NodeMapGetEnumEntryCount(nodemap_handle, to_bytes(node_name))
    if count <= 0:
        return []

    entries = []
    buf = create_string_buffer(64)
    for i in range(count):
        if NodeMapGetEnumEntry(nodemap_handle, to_bytes(node_name), i, buf, 64) == 0:
            entries.append(buf.value.decode('utf-8'))
    return entries
