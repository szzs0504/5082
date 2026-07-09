# OCT 相机采集系统

光学相干断层扫描(OCT)相机图像采集软件。

## 文档索引

| 文档 | 说明 |
|------|------|
| [CLAUDE.md](CLAUDE.md) | 项目技术文档、架构、代码索引、已知问题 |
| **项目文档 docs/** | |
| [docs/项目说明文档.md](docs/项目说明文档.md) | 技术架构、模块设计、采集流程 |
| [docs/项目进度跟踪.md](docs/项目进度跟踪.md) | 功能完成度、问题追踪、待办事项 |
| [docs/项目变更记录.md](docs/项目变更记录.md) | 代码修改历史、问题修复记录 |
| [docs/UI到SDK调用链说明.md](docs/UI到SDK调用链说明.md) | UI到SDK完整调用链路 |
| [docs/SDK接口说明.md](docs/SDK接口说明.md) | SDK C接口详细说明 |
| **源码目录** | |
| [app/](app/) | Python应用程序源码 |
| [wrapper/](wrapper/) | C++ SDK wrapper |
| [sdk/](sdk/) | OCT SDK头文件和示例代码 |

## 快速开始

### 运行程序

```bash
cd e:\AI\capture\app
python main.py
```

### 编译C++ Wrapper

使用 Visual Studio 打开 `wrapper\OcSdkWrapper.sln`，选择 Release | x64 配置，重新生成解决方案。

或者使用命令行：
```bash
cd wrapper
msbuild OcSdkWrapper.sln /p:Configuration=Release /p:Platform=x64 /t:Rebuild
```

编译后的 DLL: `wrapper\x64\Release\OcSdkWrapper.dll`

需要手动复制到 `app\OcSdkWrapper.dll`

## 系统要求

- Windows 10/11
- Python 3.9+
- Visual Studio 2022 (编译C++ wrapper用)
- OCT GigE/U3V 相机

## 调试

查看详细采集日志，在程序运行时观察控制台输出：
- `[CAPTURE]` 前缀的日志来自采集线程
- `fps=0, bw=0` 表示相机没有发送数据
- RoceDrv错误通常是正常的网络适配器探测日志

## 项目结构

```
e:\AI\capture\
├── CLAUDE.md       # 技术文档（代码索引、架构、问题排查）
├── app/            # Python应用
│   ├── main.py    # 入口点
│   ├── sdk/       # SDK bindings
│   └── ui/        # PyQt5界面
├── wrapper/        # C++ SDK wrapper
└── sdk/          # 原始OCT SDK
```

## 故障排除

### 相机连接但无图像
1. 检查相机IP是否与主机在同一子网
2. 确认 `GevStreamChannelDestinationAddress` 已设置为正确的主机IP
3. 重新编译 C++ wrapper（如果代码有更新）

### DLL加载失败
1. 确认 `app\OcSdkWrapper.dll` 存在且为最新版本
2. 重新编译 wrapper 并复制到 app 目录
