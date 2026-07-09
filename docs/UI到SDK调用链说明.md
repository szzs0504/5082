# UI 到 SDK 调用链说明文档

| 项目 | 内容 |
|------|------|
| 版本 | v1.0 |
| 创建日期 | 2026-07-08 |
| 最后更新 | 2026-07-08 |

---

## 1. 概述

本文档描述从 PyQt5 UI 到 OCT SDK 的完整调用链路，包括设备发现、连接、参数配置、图像采集的全流程。

### 1.1 调用层次结构

```
┌─────────────────────────────────────────────────────────────┐
│                    UI 层 (PyQt5)                            │
│  MainWindow ← ControlPanel ← PreviewWidget                  │
└─────────────────────────────────────────────────────────────┘
                           ↓
┌─────────────────────────────────────────────────────────────┐
│                  Python SDK 包装层                           │
│  DeviceDiscovery / Device / Stream / NodeMap / Buffer       │
└─────────────────────────────────────────────────────────────┘
                           ↓
┌─────────────────────────────────────────────────────────────┐
│              ctypes 绑定层 (bindings.py)                    │
│  调用 OcSdkWrapper.dll 函数                                  │
└─────────────────────────────────────────────────────────────┘
                           ↓
┌─────────────────────────────────────────────────────────────┐
│              C++ SDK Wrapper (OcSdkWrapper.cpp)            │
└─────────────────────────────────────────────────────────────┘
                           ↓
┌─────────────────────────────────────────────────────────────┐
│              OCT Native SDK (C++)                           │
│  OcDevice / OcStream / OcGenINodeMap                       │
└─────────────────────────────────────────────────────────────┘
```

---

## 2. 设备发现流程

### 2.1 UI 触发

```
用户点击"刷新设备"按钮
    ↓
ControlPanel.refresh_clicked 信号
    ↓
MainWindow._on_refresh()
```

### 2.2 代码实现

| 层级 | 代码位置 | 说明 |
|------|----------|------|
| UI | `main_window.py:397-415` | `_on_refresh()` 处理函数 |
| SDK | `device.py:174-253` | `DeviceDiscovery` 类 |
| Bindings | `bindings.py:75-101` | Discovery 函数绑定 |

### 2.3 调用序列

```python
# 1. 创建设备发现对象
self._discovery = DeviceDiscovery()

# 2. 调用 SDK 发现设备
devices = self._discovery.find(timeout=5000)

# 内部调用链:
# DeviceDiscovery.find()
#   → bindings.DiscoveryFind(self._handle)
#     → OcDeviceDiscovery::Find()
#
# DeviceDiscovery.devices
#   → bindings.DiscoveryGetDeviceCount(self._handle)
#   → bindings.DiscoveryGetDeviceInfo(self._handle, i)
```

---

## 3. 设备连接流程

### 3.1 UI 触发

```
用户选择设备并点击"连接"按钮
    ↓
ControlPanel.connect_clicked 信号
    ↓
MainWindow._on_connect()
```

### 3.2 代码实现

| 层级 | 代码位置 | 说明 |
|------|----------|------|
| UI | `main_window.py:422-459` | `_on_connect()` 处理函数 |
| SDK | `device.py:89-149` | `Device` 类 |
| Bindings | `bindings.py:169-191` | Device 函数绑定 |

### 3.3 调用序列

```python
# 1. 从设备列表创建设备对象
device_info = devices[self._selected_device_index]
self._device = Device(device_info)

# 内部:
# Device.__init__(device_info)
#   → bindings.CreateDevice(device_info.handle)
#     → OcDevice::CreateDevice()

# 2. 连接设备
self._device.connect()

# 内部:
# Device.connect()
#   → bindings.DeviceConnect(self._handle)
#     → OcDevice::Connect()

# 3. 获取 NodeMap (GenICam 参数接口)
self._nodemap = self._device.nodemap

# 内部:
# Device.nodemap (property)
#   → bindings.DeviceGetNodeMap(self._handle)
#     → OcDevice::GetNodeMap()
```

---

## 4. 参数配置流程

### 4.1 可配置参数

| 参数 | UI控件 | SDK方法 | GenICam节点 |
|------|--------|---------|-------------|
| 曝光时间 | `spin_exposure` | `set_float("ExposureTime_ms", value)` | `ExposureTime_ms` |
| 转换增益 | `radio_lcg/hcg` | `set_enum("ConversionGain", mode)` | `ConversionGain` |
| 模拟增益 | `combo_gain_level` | `set_enum("AnalogGain", level)` | `AnalogGain` |
| 像素格式 | `combo_pixel_format` | `set_enum("PixelFormat", fmt)` | `PixelFormat` |
| 帧率 | `spin_frame_rate` | `set_float("FrameRate_FPS", value)` | `FrameRate_FPS` |

### 4.2 参数修改触发流程

```
用户修改参数控件值
    ↓
ControlPanel 发出信号 (如 exposure_changed)
    ↓
MainWindow 槽函数处理 (如 _on_exposure_changed)
    ↓
调用 NodeMap 方法设置参数
```

### 4.3 代码实现

| 层级 | 代码位置 | 说明 |
|------|----------|------|
| UI | `main_window.py:572-607` | 参数变化处理函数 |
| SDK | `nodemap.py:19-74` | 参数 get/set 方法 |
| Bindings | `bindings.py:202-255` | NodeMap 函数绑定 |

### 4.4 调用序列 (以曝光时间为例)

```python
# 用户修改曝光时间 → _on_exposure_changed(value)
self._nodemap.set_float("ExposureTime_ms", value)

# 内部调用链:
# NodeMap.set_float(name, value)
#   → bindings.NodeMapSetFloatValue(self._handle, name, value)
#     → OcGenIFloat::SetValue(value)
```

---

## 5. 图像采集流程

### 5.1 采集模式

| 模式 | UI按钮 | capture_count | frame_rate | 保存 |
|------|--------|---------------|------------|------|
| 实时采集 | `btn_realtime` | 0 (无限) | 用户设置 | 否 |
| 单帧采集 | `btn_single` | 1 | 0 (无限制) | 否 |
| N帧采集 | `btn_capture_n` | 用户设置 | 0 | 是 |

### 5.2 UI 触发

```
用户点击采集按钮 (实时/单帧/N帧)
    ↓
ControlPanel 发出信号 (realtime_clicked / single_clicked / capture_n_clicked)
    ↓
MainWindow._on_realtime() / _on_single() / _on_capture_n()
    ↓
调用 _start_capture(mode)
```

### 5.3 代码实现

| 层级 | 代码位置 | 说明 |
|------|----------|------|
| UI - 触发 | `main_window.py:780-823` | 采集按钮处理 |
| UI - 启动 | `main_window.py:828-953` | `_start_capture()` |
| 采集线程 | `main_window.py:72-280` | `CaptureThread` 类 |
| SDK - Stream | `stream.py:167-266` | `Stream` 类 |
| SDK - Buffer | `stream.py:8-165` | `Buffer` 类 |
| Bindings | `bindings.py:259-294` | Stream 函数绑定 |

### 5.4 完整调用序列

```
_start_capture(mode)
│
├── 1. [GigE] 协商 PacketSize
│   └── device.negotiate_packet_size(0)
│       → bindings.DeviceNegotiatePacketSize(handle, 0)
│
├── 2. 获取 Stream 对象
│   └── stream = device.stream
│       → bindings.DeviceCreateStream(handle)  # 创建流
│       → bindings.DeviceGetStream(handle)     # 获取流句柄
│
├── 3. 配置 Stream
│   └── stream.set_retrieve_mode(LATEST_MODE)
│       → bindings.StreamSetRetrieveMode(handle, LATEST_MODE)
│
├── 4. 启动 CaptureThread
│   └── CaptureThread(stream, nodemap, save_dir, count, frame_rate)
│       → thread.start()  # 启动线程
│
├── 5. 发送 AcquisitionStart 命令
│   └── nodemap.start_acquisition()
│       → bindings.NodeMapExecuteCommand(handle, "AcquisitionStart")
│       → OcGenICommand::Execute()
│
└── [CaptureThread 内部循环]
    │
    ├── 6. 等待图像帧
    │   └── buffer = stream.retrieve_buffer(timeout=500)
    │       → bindings.StreamRetrieveBuffer(handle, timeout)
    │       → OcStream::RetrieveBuffer()
    │
    ├── 7. 获取图像数据
    │   └── buffer.get_numpy_array(width, height, pixel_format)
    │       → bindings.BufferGetData(handle)
    │       → 转换为 numpy 数组
    │
    ├── 8. 归还缓冲区
    │   └── stream.queue_buffer(buffer)
    │       → bindings.StreamQueueBuffer(handle, buffer)
    │       → OcStream::QueueBuffer()
    │
    └── 9. 发送信号到 UI
        └── emit frame_acquired(image, mean, block_id)
            → PreviewWidget.update_image()
```

### 5.5 关键 SDK 调用说明

#### DeviceCreateStream

```cpp
// bindings.py
DeviceCreateStream = _dll.DeviceCreateStream
DeviceCreateStream.argtypes = [c_handle]
DeviceCreateStream.restype = c_int

// C++ wrapper (OcSdkWrapper.cpp)
OC_WRAPPER_API int DeviceCreateStream(void* hDevice) {
    // 根据设备类型创建流
    if (devType == GigeDevice) {
        // GigE: 调用 CreateAndOpenStream
        result = gige->CreateAndOpenStream(0, OcString(), 0, 0, 128);
    } else if (devType == U3VDevice) {
        // USB3 Vision: 调用 CreateAndOpenStream
        result = u3v->CreateAndOpenStream();
    }
}
```

#### StreamRetrieveBuffer

```cpp
// bindings.py
StreamRetrieveBuffer = _dll.StreamRetrieveBuffer
StreamRetrieveBuffer.argtypes = [c_handle, POINTER(c_handle), c_int]
StreamRetrieveBuffer.restype = c_int

// C++ wrapper
OC_WRAPPER_API int StreamRetrieveBuffer(void* hStream, void** buf, int timeout_ms) {
    result = hStream->RetrieveBuffer(&buffer, timeout_ms);
    // 返回: 0=成功, -1=超时, 负数=错误
}
```

---

## 6. 停止采集流程

### 6.1 UI 触发

```
用户点击"停止"按钮
    ↓
ControlPanel.stop_clicked 信号
    ↓
MainWindow._on_stop()
```

### 6.2 调用序列

```python
_on_stop()
│
├── 1. 发送 AcquisitionStop 命令
│   └── nodemap.stop_acquisition()
│       → bindings.NodeMapExecuteCommand(handle, "AcquisitionStop")
│
└── 2. 停止 CaptureThread
    └── capture_thread.stop()
        → self._running = False
        → 线程退出循环
```

---

## 7. 设备断开流程

### 7.1 UI 触发

```
用户点击"断开"按钮
    ↓
ControlPanel.disconnect_clicked 信号
    ↓
MainWindow._on_disconnect()
```

### 7.2 调用序列

```python
_on_disconnect()
│
├── 1. 停止采集 (如果正在采集)
│   └── _on_stop()
│
├── 2. 关闭 Stream
│   └── device.close_stream()
│       → bindings.DeviceCloseStream(handle)
│       → OcDevice::CloseAndFreeStream()
│
└── 3. 断开设备
    └── device.disconnect()
        → bindings.DeviceDisconnect(handle)
        → OcDevice::DisConnect()
```

---

## 8. 文件索引

| 文件 | 路径 | 说明 |
|------|------|------|
| UI 主窗口 | [app/ui/main_window.py](app/ui/main_window.py) | 采集逻辑、CaptureThread |
| UI 控制面板 | [app/ui/control_panel.py](app/ui/control_panel.py) | 参数配置控件 |
| UI 预览 | [app/ui/preview_widget.py](app/ui/preview_widget.py) | 图像显示 |
| Device 包装 | [app/sdk/device.py](app/sdk/device.py) | Device/Discovery 类 |
| Stream 包装 | [app/sdk/stream.py](app/sdk/stream.py) | Stream/Buffer 类 |
| NodeMap 包装 | [app/sdk/nodemap.py](app/sdk/nodemap.py) | GenICam 参数访问 |
| ctypes 绑定 | [app/sdk/bindings.py](app/sdk/bindings.py) | DLL 函数绑定 |
| C++ Wrapper | [wrapper/src/OcSdkWrapper.cpp](wrapper/src/OcSdkWrapper.cpp) | C++ SDK 封装 |
