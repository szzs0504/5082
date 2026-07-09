# OCT SDK 接口说明文档

| 项目 | 内容 |
|------|------|
| 版本 | v1.0 |
| 创建日期 | 2026-07-08 |
| 最后更新 | 2026-07-08 |

---

## 1. 概述

本文档描述 OcSdkWrapper.dll 提供的完整 SDK 接口，包括设备发现、设备操作、参数配置、图像采集等功能。

### 1.1 接口层次

```
┌─────────────────────────────────────────────────────────────┐
│                    Python ctypes 层                         │
│         bindings.py - 函数声明、类型映射、错误处理            │
└─────────────────────────────────────────────────────────────┘
                           ↓
┌─────────────────────────────────────────────────────────────┐
│                    C++ Wrapper 层                           │
│        OcSdkWrapper.cpp - C接口封装、原生SDK调用             │
└─────────────────────────────────────────────────────────────┘
                           ↓
┌─────────────────────────────────────────────────────────────┐
│                    OCT 原生 SDK                             │
│        OcDevice / OcStream / OcGenINodeMap                  │
└─────────────────────────────────────────────────────────────┘
```

### 1.2 接口分类

| 分类 | 函数数量 | 说明 |
|------|----------|------|
| 设备发现 | 7 | DiscoveryFind, GetDeviceCount, GetDeviceInfo 等 |
| 设备信息 | 13 | GetType, GetName, GetSerialNumber 等 |
| 设备操作 | 6 | Connect, Disconnect, CreateDevice 等 |
| 参数配置 | 14 | NodeMapGet/Set Int/Float/Enum, ExecuteCommand 等 |
| 流操作 | 9 | CreateStream, RetrieveBuffer, QueueBuffer 等 |
| 缓冲区 | 7 | GetWidth, GetHeight, GetData 等 |
| 采集卡 | 7 | FindCaptureCards, CreateCaptureCardControl 等 |
| 错误处理 | 2 | GetLastErrorString, GetErrorCodeString |

---

## 2. 设备发现接口

### 2.1 CreateDeviceDiscovery

**C 签名**:
```c
void* CreateDeviceDiscovery(int deviceType);
```

**Python 绑定**:
```python
CreateDeviceDiscovery = _dll.CreateDeviceDiscovery
CreateDeviceDiscovery.argtypes = [c_int]
CreateDeviceDiscovery.restype = c_handle
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| deviceType | int | 设备类型: 0=所有, 1=GigE, 2=U3V |

**返回**: 设备发现句柄，失败返回 NULL

**示例**:
```python
# 发现所有设备
discovery = DeviceDiscovery()

# 只发现 GigE 设备
discovery = DeviceDiscovery(device_type=1)
```

---

### 2.2 DiscoveryFind

**C 签名**:
```c
int DiscoveryFind(void* hDiscovery);
```

**Python 绑定**:
```python
DiscoveryFind = _dll.DiscoveryFind
DiscoveryFind.argtypes = [c_handle]
DiscoveryFind.restype = c_int
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hDiscovery | void* | 设备发现句柄 |

**返回**: 发现设备数量，失败返回 -1

**示例**:
```python
count = discovery.find(timeout=5000)
```

---

### 2.3 DiscoveryGetDeviceCount

**C 签名**:
```c
int DiscoveryGetDeviceCount(void* hDiscovery);
```

**Python 绑定**:
```python
DiscoveryGetDeviceCount = _dll.DiscoveryGetDeviceCount
DiscoveryGetDeviceCount.argtypes = [c_handle]
DiscoveryGetDeviceCount.restype = c_int
```

**返回**: 已发现设备数量

---

### 2.4 DiscoveryGetDeviceInfo

**C 签名**:
```c
void* DiscoveryGetDeviceInfo(void* hDiscovery, int index);
```

**Python 绑定**:
```python
DiscoveryGetDeviceInfo = _dll.DiscoveryGetDeviceInfo
DiscoveryGetDeviceInfo.argtypes = [c_handle, c_int]
DiscoveryGetDeviceInfo.restype = c_handle
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hDiscovery | void* | 设备发现句柄 |
| index | int | 设备索引 (从0开始) |

**返回**: 设备信息句柄

---

### 2.5 DiscoverySetCrossNetworkIPList

**C 签名**:
```c
int DiscoverySetCrossNetworkIPList(void* hDiscovery, const char* ipList);
```

**Python 绑定**:
```python
DiscoverySetCrossNetworkIPList = _dll.DiscoverySetCrossNetworkIPList
DiscoverySetCrossNetworkIPList.argtypes = [c_handle, c_char_p]
DiscoverySetCrossNetworkIPList.restype = c_int
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hDiscovery | void* | 设备发现句柄 |
| ipList | string | IP列表，逗号分隔 |

**返回**: 0成功，-1失败

---

### 2.6 DestroyDeviceDiscovery

**C 签名**:
```c
void DestroyDeviceDiscovery(void* hDiscovery);
```

**Python 绑定**:
```python
DestroyDeviceDiscovery = _dll.DestroyDeviceDiscovery
DestroyDeviceDiscovery.argtypes = [c_handle]
DestroyDeviceDiscovery.restype = None
```

---

## 3. 设备信息接口

### 3.1 DeviceInfoGetType

**C 签名**:
```c
int DeviceInfoGetType(void* hInfo);
```

**Python 绑定**:
```python
DeviceInfoGetType = _dll.DeviceInfoGetType
DeviceInfoGetType.argtypes = [c_handle]
DeviceInfoGetType.restype = c_int
```

**返回**:
| 值 | 说明 |
|----|------|
| 0 | U3V (USB3 Vision) |
| 1 | GigE (GigE Vision) |
| 2 | Unknown |

---

### 3.2 DeviceInfoGetName

**C 签名**:
```c
const char* DeviceInfoGetName(void* hInfo);
```

**Python 绑定**:
```python
DeviceInfoGetName = _dll.DeviceInfoGetName
DeviceInfoGetName.argtypes = [c_handle]
DeviceInfoGetName.restype = c_char_p
```

**返回**: 设备名称字符串

---

### 3.3 DeviceInfoGetSerialNumber

**C 签名**:
```c
const char* DeviceInfoGetSerialNumber(void* hInfo);
```

**Python 绑定**:
```python
DeviceInfoGetSerialNumber = _dll.DeviceInfoGetSerialNumber
DeviceInfoGetSerialNumber.argtypes = [c_handle]
DeviceInfoGetSerialNumber.restype = c_char_p
```

**返回**: 设备序列号字符串

---

### 3.4 DeviceInfoIsCanConnect

**C 签名**:
```c
int DeviceInfoIsCanConnect(void* hInfo);
```

**Python 绑定**:
```python
DeviceInfoIsCanConnect = _dll.DeviceInfoIsCanConnect
DeviceInfoIsCanConnect.argtypes = [c_handle]
DeviceInfoIsCanConnect.restype = c_int
```

**返回**: 1=可连接，0=不可连接

---

### 3.5 其他设备信息函数

| 函数 | 返回类型 | 说明 |
|------|----------|------|
| DeviceInfoGetAccessMode | int | 访问模式 (Free/Control/Exclusive/ReadOnly) |
| DeviceInfoGetDevicePath | string | 设备路径 |
| DeviceInfoGetManufacturerName | string | 制造商名称 |
| DeviceInfoGetModelName | string | 型号名称 |
| DeviceInfoGetDeviceVersion | string | 设备版本 |
| DeviceInfoIsDriverInstalled | int | 驱动是否已安装 |
| DeviceInfoIsCaptureCardDevice | int | 是否为采集卡设备 |
| DeviceInfoClone | void* | 克隆设备信息 |
| DestroyDeviceInfo | void | 销毁设备信息 |

---

## 4. 设备操作接口

### 4.1 CreateDevice

**C 签名**:
```c
void* CreateDevice(void* hInfo);
```

**Python 绑定**:
```python
CreateDevice = _dll.CreateDevice
CreateDevice.argtypes = [c_handle]
CreateDevice.restype = c_handle
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hInfo | void* | 设备信息句柄 |

**返回**: 设备句柄

**示例**:
```python
device_info = discovery.devices[0]
device = Device(device_info)
```

---

### 4.2 DeviceConnect

**C 签名**:
```c
int DeviceConnect(void* hDevice);
```

**Python 绑定**:
```python
DeviceConnect = _dll.DeviceConnect
DeviceConnect.argtypes = [c_handle]
DeviceConnect.restype = c_int
```

**返回**: 0成功，错误码失败

---

### 4.3 DeviceDisconnect

**C 签名**:
```c
void DeviceDisconnect(void* hDevice);
```

**Python 绑定**:
```python
DeviceDisconnect = _dll.DeviceDisconnect
DeviceDisconnect.argtypes = [c_handle]
DeviceDisconnect.restype = None
```

---

### 4.4 DeviceIsConnected

**C 签名**:
```c
int DeviceIsConnected(void* hDevice);
```

**Python 绑定**:
```python
DeviceIsConnected = _dll.DeviceIsConnected
DeviceIsConnected.argtypes = [c_handle]
DeviceIsConnected.restype = c_int
```

**返回**: 1=已连接，0=未连接

---

### 4.5 DeviceGetType

**C 签名**:
```c
int DeviceGetType(void* hDevice);
```

**Python 绑定**:
```python
DeviceGetType = _dll.DeviceGetType
DeviceGetType.argtypes = [c_handle]
DeviceGetType.restype = c_int
```

**返回**: 设备类型 (0=U3V, 1=GigE, 2=Unknown)

---

### 4.6 DestroyDevice

**C 签名**:
```c
void DestroyDevice(void* hDevice);
```

---

## 5. NodeMap 参数配置接口

NodeMap 提供对 GenICam 参数的访问，用于配置曝光时间、增益、帧率等相机参数。

### 5.1 DeviceGetNodeMap

**C 签名**:
```c
void* DeviceGetNodeMap(void* hDevice);
```

**Python 绑定**:
```python
DeviceGetNodeMap = _dll.DeviceGetNodeMap
DeviceGetNodeMap.argtypes = [c_handle]
DeviceGetNodeMap.restype = c_handle
```

**返回**: NodeMap 句柄

---

### 5.2 NodeMapGetIntValue / NodeMapSetIntValue

**C 签名**:
```c
int NodeMapGetIntValue(void* hNodeMap, const char* name, int64_t* value);
int NodeMapSetIntValue(void* hNodeMap, const char* name, int64_t value);
```

**Python 绑定**:
```python
NodeMapGetIntValue = _dll.NodeMapGetIntValue
NodeMapGetIntValue.argtypes = [c_handle, c_char_p, POINTER(c_int64)]
NodeMapGetIntValue.restype = c_int

NodeMapSetIntValue = _dll.NodeMapSetIntValue
NodeMapSetIntValue.argtypes = [c_handle, c_char_p, c_int64]
NodeMapSetIntValue.restype = c_int
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hNodeMap | void* | NodeMap 句柄 |
| name | string | 参数名称 |
| value | int64 | 参数值 |

**返回**: 0成功，-1节点不存在，错误码失败

---

### 5.3 NodeMapGetFloatValue / NodeMapSetFloatValue

**C 签名**:
```c
int NodeMapGetFloatValue(void* hNodeMap, const char* name, double* value);
int NodeMapSetFloatValue(void* hNodeMap, const char* name, double value);
```

**Python 绑定**:
```python
NodeMapGetFloatValue = _dll.NodeMapGetFloatValue
NodeMapGetFloatValue.argtypes = [c_handle, c_char_p, POINTER(c_double)]
NodeMapGetFloatValue.restype = c_int

NodeMapSetFloatValue = _dll.NodeMapSetFloatValue
NodeMapSetFloatValue.argtypes = [c_handle, c_char_p, c_double]
NodeMapSetFloatValue.restype = c_int
```

**常见浮点参数**:
| 参数名 | 说明 | 示例值 |
|--------|------|--------|
| ExposureTime_ms | 曝光时间 (毫秒) | 1.0 ~ 100.0 |
| FrameRate_FPS | 帧率 | 1.0 ~ 120.0 |

---

### 5.4 NodeMapGetEnumStr / NodeMapSetEnumStr

**C 签名**:
```c
int NodeMapGetEnumStr(void* hNodeMap, const char* name, char* buf, int bufSize);
int NodeMapSetEnumStr(void* hNodeMap, const char* name, const char* value);
```

**Python 绑定**:
```python
NodeMapGetEnumStr = _dll.NodeMapGetEnumStr
NodeMapGetEnumStr.argtypes = [c_handle, c_char_p, c_char_p, c_int]
NodeMapGetEnumStr.restype = c_int

NodeMapSetEnumStr = _dll.NodeMapSetEnumStr
NodeMapSetEnumStr.argtypes = [c_handle, c_char_p, c_char_p]
NodeMapSetEnumStr.restype = c_int
```

**常见枚举参数**:
| 参数名 | 说明 | 可选值 |
|--------|------|--------|
| ConversionGain | 转换增益 | LCG, HCG |
| AnalogGain | 模拟增益 | GainX1, GainX2, GainX4, GainX8 |
| PixelFormat | 像素格式 | Mono12, Mono14 |

---

### 5.5 NodeMapExecuteCommand

**C 签名**:
```c
int NodeMapExecuteCommand(void* hNodeMap, const char* name);
```

**Python 绑定**:
```python
NodeMapExecuteCommand = _dll.NodeMapExecuteCommand
NodeMapExecuteCommand.argtypes = [c_handle, c_char_p]
NodeMapExecuteCommand.restype = c_int
```

**常用命令**:
| 命令名 | 说明 |
|--------|------|
| AcquisitionStart | 开始采集 |
| AcquisitionStop | 停止采集 |
| TriggerSoftware | 软件触发 |

---

### 5.6 NodeMapNodeExists

**C 签名**:
```c
int NodeMapNodeExists(void* hNodeMap, const char* name);
```

**返回**: 1=节点存在，0=不存在

---

### 5.7 其他 NodeMap 函数

| 函数 | 说明 |
|------|------|
| NodeMapGetIntRange | 获取整型参数范围 (min, max, inc) |
| NodeMapGetFloatRange | 获取浮点参数范围 (min, max) |
| NodeMapGetEnumEntryCount | 获取枚举条目数量 |
| NodeMapGetEnumEntry | 获取指定索引的枚举条目 |
| NodeMapGetNodeType | 获取节点类型字符串 |

---

## 6. 流操作接口

### 6.1 DeviceCreateStream

**C 签名**:
```c
int DeviceCreateStream(void* hDevice);
```

**Python 绑定**:
```python
DeviceCreateStream = _dll.DeviceCreateStream
DeviceCreateStream.argtypes = [c_handle]
DeviceCreateStream.restype = c_int
```

**返回**: 0成功，错误码失败

**说明**: 根据设备类型自动创建 GigE 或 U3V 流通道

---

### 6.2 DeviceNegotiatePacketSize

**C 签名**:
```c
int DeviceNegotiatePacketSize(void* hDevice, uint32_t packetSize);
```

**Python 绑定**:
```python
DeviceNegotiatePacketSize = _dll.DeviceNegotiatePacketSize
DeviceNegotiatePacketSize.argtypes = [c_handle, c_uint32]
DeviceNegotiatePacketSize.restype = c_int
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hDevice | void* | 设备句柄 |
| packetSize | uint32 | 数据包大小 (0=自动) |

**返回**: 0成功，错误码失败

**说明**: 仅适用于 GigE 设备，用于协商最佳 PacketSize

---

### 6.3 DeviceGetStream

**C 签名**:
```c
void* DeviceGetStream(void* hDevice);
```

**返回**: 流句柄

---

### 6.4 StreamRetrieveBuffer

**C 签名**:
```c
int StreamRetrieveBuffer(void* hStream, void** buf, int timeout_ms);
```

**Python 绑定**:
```python
StreamRetrieveBuffer = _dll.StreamRetrieveBuffer
StreamRetrieveBuffer.argtypes = [c_handle, POINTER(c_handle), c_int]
StreamRetrieveBuffer.restype = c_int
```

**参数**:
| 参数 | 类型 | 说明 |
|------|------|------|
| hStream | void* | 流句柄 |
| buf | void** | 输出缓冲区指针 |
| timeout_ms | int | 超时时间 (毫秒)，-1=无限等待 |

**返回**:
| 值 | 说明 |
|----|------|
| 0 | 成功 |
| -1 | 超时 |
| 负数 | 其他错误 |

---

### 6.5 StreamQueueBuffer

**C 签名**:
```c
int StreamQueueBuffer(void* hStream, void* buf);
```

**Python 绑定**:
```python
StreamQueueBuffer = _dll.StreamQueueBuffer
StreamQueueBuffer.argtypes = [c_handle, c_handle]
StreamQueueBuffer.restype = c_int
```

**说明**: 采集完图像后必须调用此函数归还缓冲区

---

### 6.6 StreamSetRetrieveMode

**C 签名**:
```c
int StreamSetRetrieveMode(void* hStream, int mode);
```

**参数**:
| mode | 说明 |
|------|------|
| 0 | SEQUENTIAL - 顺序接收 |
| 1 | LATEST - 只接收最新帧 |
| 2 | DELETECACHE - 删除缓存 |

---

### 6.7 StreamGetStats

**C 签名**:
```c
void StreamGetStats(void* hStream, double* fps, uint64_t* frameCount,
                    uint64_t* errorFrameCount, double* bandwidth);
```

**Python 绑定**:
```python
StreamGetStats = _dll.StreamGetStats
StreamGetStats.argtypes = [c_handle, POINTER(c_double), POINTER(c_uint64),
                           POINTER(c_uint64), POINTER(c_double)]
StreamGetStats.restype = None
```

**输出参数**:
| 参数 | 说明 |
|------|------|
| fps | 当前帧率 |
| frameCount | 累计帧数 |
| errorFrameCount | 错误帧数 |
| bandwidth | 带宽 (MB/s) |

---

### 6.8 其他流函数

| 函数 | 返回 | 说明 |
|------|------|------|
| DeviceCloseStream | void | 关闭并释放流 |
| StreamIsOpen | int | 流是否打开 (1=是) |
| StreamGetChannelID | int | 流通道ID |

---

## 7. 缓冲区接口

### 7.1 BufferGetWidth / BufferGetHeight

**C 签名**:
```c
int BufferGetWidth(void* hBuffer);
int BufferGetHeight(void* hBuffer);
```

**返回**: 图像宽度/高度 (像素)

---

### 7.2 BufferGetSize

**C 签名**:
```c
int BufferGetSize(void* hBuffer);
```

**返回**: 数据大小 (字节)

---

### 7.3 BufferGetData

**C 签名**:
```c
const uint8_t* BufferGetData(void* hBuffer);
```

**Python 绑定**:
```python
BufferGetData = _dll.BufferGetData
BufferGetData.argtypes = [c_handle]
BufferGetData.restype = POINTER(c_uint8)
```

**返回**: 原始图像数据指针

**示例**:
```python
# 获取 numpy 数组
ptr = bindings.BufferGetData(buffer._handle)
data = np.ctypeslib.as_array(ptr, shape=(height, width))
```

---

### 7.4 BufferGetBlockID

**C 签名**:
```c
uint64_t BufferGetBlockID(void* hBuffer);
```

**返回**: 图像块ID

---

### 7.5 BufferClone / DestroyBuffer

**C 签名**:
```c
void* BufferClone(void* hBuffer);
void DestroyBuffer(void* hBuffer);
```

**说明**: Clone 创建缓冲区副本，Destroy 释放缓冲区

---

## 8. 采集卡接口

### 8.1 FindCaptureCards

**C 签名**:
```c
int FindCaptureCards(void);
```

**返回**: 发现采集卡数量

---

### 8.2 CreateCaptureCardControl

**C 签名**:
```c
void* CreateCaptureCardControl(void* cardInfo);
```

**返回**: 采集卡控制句柄

---

## 9. 错误处理接口

### 9.1 GetLastErrorString

**C 签名**:
```c
const char* GetLastErrorString(void);
```

**Python 绑定**:
```python
GetLastErrorString = _dll.GetLastErrorString
GetLastErrorString.argtypes = []
GetLastErrorString.restype = c_char_p
```

**返回**: 最后一次错误的详细描述字符串

---

### 9.2 GetErrorCodeString

**C 签名**:
```c
const char* GetErrorCodeString(int errorCode);
```

**Python 绑定**:
```python
GetErrorCodeString = _dll.GetErrorCodeString
GetErrorCodeString.argtypes = [c_int]
GetErrorCodeString.restype = c_char_p
```

**错误码对照表**:
| 错误码 | 说明 |
|--------|------|
| 0 | OK |
| -1001 | GENICAM_ERROR |
| -1002 | INVALID_PARAMETER |
| -1003 | REGISTER_RW_ERROR |
| -1004 | DRIVER_ERROR |
| -1005 | DEVICE_ERROR |
| -1006 | STREAM_ERROR |
| -1007 | STREAM_TIMEOUT |
| -1008 | CMDACK_TIMEOUT |
| -1009 | CONVER_ERROR |
| -1010 | CAPTURECARD_ERROR |
| -1 | UNKNOWN_ERROR |

---

## 10. 错误码表

| 错误码 | 常量名 | 说明 |
|--------|--------|------|
| 0 | OK | 成功 |
| -1 | ERROR | 通用错误 |
| -1001 | GENICAM_ERROR | GenICam 操作错误 |
| -1002 | INVALID_PARAMETER | 无效参数 |
| -1003 | REGISTER_RW_ERROR | 寄存器读写错误 |
| -1004 | DRIVER_ERROR | 驱动错误 |
| -1005 | DEVICE_ERROR | 设备错误 |
| -1006 | STREAM_ERROR | 流操作错误 |
| -1007 | STREAM_TIMEOUT | 流超时 |
| -1008 | CMDACK_TIMEOUT | 命令响应超时 |
| -1009 | CONVER_ERROR | 转换错误 |
| -1010 | CAPTURECARD_ERROR | 采集卡错误 |

---

## 11. 设备类型常量

| 值 | 常量名 | 说明 |
|----|--------|------|
| 0 | DEVICE_TYPE_U3V | USB3 Vision 设备 |
| 1 | DEVICE_TYPE_GIGE | GigE Vision 设备 |
| 2 | DEVICE_TYPE_UNKNOWN | 未知设备类型 |

---

## 12. 访问模式常量

| 值 | 常量名 | 说明 |
|----|--------|------|
| 0 | ACCESS_MODE_UNKNOWN | 未知模式 |
| 1 | ACCESS_MODE_FREE | 自由访问 |
| 2 | ACCESS_MODE_CONTROL | 控制访问 |
| 3 | ACCESS_MODE_EXCLUSIVE | 独占访问 |
| 4 | ACCESS_MODE_READONLY | 只读访问 |

---

## 13. 采集模式常量

| 值 | 常量名 | 说明 |
|----|--------|------|
| 0 | SEQUENTIAL_MODE | 顺序接收模式 |
| 1 | LATEST_MODE | 只接收最新帧 |
| 2 | DELETECACHE_MODE | 删除缓存模式 |

---

## 14. 使用示例

### 14.1 完整采集流程

```python
from app.sdk.bindings import *
from app.sdk.device import Device, DeviceDiscovery
from app.sdk.stream import Stream
from app.sdk.nodemap import NodeMap

# 1. 设备发现
discovery = DeviceDiscovery()
count = discovery.find(timeout=5000)
if count == 0:
    print("No devices found")
    exit()

# 2. 创建设备
device_info = discovery.devices[0]
device = Device(device_info)

# 3. 连接设备
if not device.connect():
    print(f"Connect failed: {device.last_error}")
    exit()

# 4. 获取 NodeMap
nodemap = device.nodemap

# 5. 配置参数
nodemap.set_float("ExposureTime_ms", 10.0)
nodemap.set_enum("ConversionGain", "LCG")

# 6. GigE 协商 PacketSize
if device.device_type == DeviceType.GIGE:
    device.negotiate_packet_size(0)

# 7. 创建流
stream = device.stream

# 8. 设置接收模式
stream.set_retrieve_mode(1)  # LATEST_MODE

# 9. 开始采集
nodemap.start_acquisition()

# 10. 采集图像
for i in range(10):
    buffer = stream.retrieve_buffer(timeout=1000)
    if buffer:
        data = buffer.get_numpy_array(1024, 768, 'Mono12')
        print(f"Frame {i}: mean={data.mean():.2f}")
        stream.queue_buffer(buffer)

# 11. 停止采集
nodemap.stop_acquisition()

# 12. 断开
device.disconnect()
```

### 14.2 错误处理示例

```python
# 检查函数返回值
result = bindings.NodeMapSetFloatValue(nodemap._handle, b"ExposureTime_ms", 10.0)
if result != 0:
    error_str = bindings.GetLastErrorString()
    error_code_str = bindings.GetErrorCodeString(result)
    print(f"Error: {error_str} (code: {result}, {error_code_str})")
```

---

## 15. 文件索引

| 文件 | 路径 | 说明 |
|------|------|------|
| SDK接口定义 | [wrapper/include/OcSdkWrapper.h](wrapper/include/OcSdkWrapper.h) | C接口头文件 |
| Wrapper实现 | [wrapper/src/OcSdkWrapper.cpp](wrapper/src/OcSdkWrapper.cpp) | C++实现 |
| Python绑定 | [app/sdk/bindings.py](app/sdk/bindings.py) | ctypes绑定 |
| Device包装 | [app/sdk/device.py](app/sdk/device.py) | Device/Discovery类 |
| Stream包装 | [app/sdk/stream.py](app/sdk/stream.py) | Stream/Buffer类 |
| NodeMap包装 | [app/sdk/nodemap.py](app/sdk/nodemap.py) | GenICam参数访问 |
| UI调用链说明 | [docs/UI到SDK调用链说明.md](docs/UI到SDK调用链说明.md) | UI到SDK调用流程 |
