# OCT 相机采集项目

## 文档索引

> 完整项目文档请参考 [README.md](README.md)

### 文档目录 `docs/`

| 文档 | 说明 |
|------|------|
| [docs/项目说明文档.md](docs/项目说明文档.md) | 技术架构、模块设计、采集流程 |
| [docs/项目进度跟踪.md](docs/项目进度跟踪.md) | 功能完成度、问题追踪、待办事项 |
| [docs/项目变更记录.md](docs/项目变更记录.md) | 代码修改历史、问题修复记录 |

---

## 项目概述

基于 Python + PyQt5 的 OCT（光学相干断层扫描）相机采集软件，使用 GigE Vision 协议连接工业相机进行图像采集。

## 技术栈

- **语言**: Python 3.9
- **GUI**: PyQt5
- **相机SDK**: OcSdkWrapper.dll (C++ wrapper for OCT SDK)
- **通信**: GigE Vision (GigE) / USB3 Vision (U3V)

## 项目结构

```
e:\AI\capture\
├── README.md              # 项目索引文档
├── CLAUDE.md              # 技术文档（本文件）
├── app\                   # Python应用程序
│   ├── main.py           # 入口点
│   ├── sdk\              # SDK包装器
│   │   ├── bindings.py   # ctypes bindings
│   │   ├── device.py    # Device/DeviceInfo包装
│   │   ├── stream.py    # Stream/Buffer包装
│   │   └── nodemap.py   # GenICam NodeMap访问
│   └── ui\              # PyQt5界面
│       ├── main_window.py # 主窗口和采集逻辑
│       ├── control_panel.py
│       └── preview_widget.py
├── wrapper\              # C++ SDK wrapper
│   ├── include\OcSdkWrapper.h
│   └── src\OcSdkWrapper.cpp
├── docs\                 # 项目文档
│   ├── 项目说明文档.md
│   ├── 项目进度跟踪.md
│   └── 项目变更记录.md
└── sdk\                 # 原始OCT SDK
```

## 关键文件

| 文件 | 作用 |
|------|------|
| [app/sdk/bindings.py](app/sdk/bindings.py) | ctypes调用OcSdkWrapper.dll |
| [app/sdk/device.py](app/sdk/device.py) | Device类，连接/断开/流创建 |
| [app/sdk/stream.py](app/sdk/stream.py) | Stream类，retrieve_buffer/queue_buffer |
| [app/sdk/nodemap.py](app/sdk/nodemap.py) | GenICam参数读写 |
| [app/ui/main_window.py](app/ui/main_window.py) | 采集逻辑，CaptureThread |
| [wrapper/src/OcSdkWrapper.cpp](wrapper/src/OcSdkWrapper.cpp) | C++ wrapper实现 |

## 采集流程

1. `DeviceDiscovery.find()` - 发现设备
2. `Device.connect()` - 连接设备
3. `Device.negotiate_packet_size()` - GigE PacketSize协商
4. `DeviceGetNodeMap()` - 获取GenICam参数接口
5. `GevStreamChannelDestinationAddress` - 设置目标IP (GigE)
6. `DeviceCreateStream()` - 创建数据流
7. `AcquisitionStart` - 开始采集
8. `StreamRetrieveBuffer()` - 获取图像帧
9. `StreamQueueBuffer()` - 归还缓冲区
10. `AcquisitionStop` - 停止采集

## 已知问题

### GigE相机网络配置
- 相机必须与主机在同一子网 (如 192.168.12.x)
- 相机如果使用 169.254.x.x 链路本地地址，需要手动配置IP
- `GevStreamChannelDestinationAddress` 必须设置为接收主机的IP

### DLL依赖
- OcSdkWrapper.dll 需要复制到 app\ 目录
- 需要 Visual Studio 2022 + v143 工具链重新编译

## 调试

设置环境变量显示DLL日志:
```bash
$env:CAPTURE_SHOW_DLL_LOGS='1'; python app/main.py
```

查看Stream统计:
- `fps`: 当前帧率
- `bw` (bandwidth): 如果为0说明相机没有发送数据
- `frames`: 累计帧数

## 编译C++ Wrapper

```bash
cd wrapper
msbuild OcSdkWrapper.sln /p:Configuration=Release /p:Platform=x64 /t:Rebuild
```

输出: `wrapper\x64\Release\OcSdkWrapper.dll`
