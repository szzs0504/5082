#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "OcDevice.h"

#include "Event.h"

#define SAFE_DELETE(Register) \
if(Register) {delete Register; Register = NULL;}


//发现设备示例
OcDeviceInfo* FindDevice();

//连接设备示例，GenICam属性操作示例
void ConnectDevice(OcDevice* Device);

//采集视频示例
void CaptureStream(OcDevice* Device);

//发现并占用系统中的采集卡示例
void FindAndOccupyCard();
void ReleaseCard();

//采集卡上发现的设备，必须使用该接口创建OcDevice句柄
OcDevice * CreateDeviceFromCard(OcDeviceInfo * Info);


int main()
{
    #ifdef _DEBUG
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    #endif
    //发现并占用系统中的采集卡
    FindAndOccupyCard();

    //发现设备 ， 并从发现设备列表里 选择一个需要连接的设备
    printf("A、[Find Device]\r\n\r\n");
    OcDeviceInfo *DeviceInfo = FindDevice();

    
    //创建设备
    printf("\r\nB、[Create Device]\r\n\r\n");
    OcDevice *Device;

    if (DeviceInfo->IsCaptureCardDevice())
        //采集卡上发现的设备，必须使用该接口创建OcDevice句柄
        Device = CreateDeviceFromCard(DeviceInfo);
    else
        Device = OcDevice::CreateDevice(DeviceInfo);
    
    
    //创建完设备后，克隆的OcDeviceInfo应当释放掉，防止内存泄露
    SAFE_DELETE(DeviceInfo);

    
    //根据需要注册设备相关事件
    SDKEventDemo SDKEvent;
    //注册设备销毁事件
    Device->RegisterCallBack(&SDKEvent, OcDeviceEvent::DeviceDestroyEvent);
    //注册设备连接事件
    Device->RegisterCallBack(&SDKEvent, OcDeviceEvent::ConnectEvent);
    //注册设备视频流事件
    Device->RegisterCallBack(&SDKEvent, OcDeviceEvent::StreamEvent);


    //连接设备
    printf("\r\nC、[Connect Device]\r\n");
    ConnectDevice(Device);

    
    //根据需要注册GenICam节点失效事件
    OcGenIInteger *WidthNode = Device->GetNodeMap()->GetIntegerReg("Width");
    GenICamNodeEventDemo GenICamNodeEvent;
    WidthNode->RegisterCallBack(&GenICamNodeEvent);
    int64_t Width;
    WidthNode->GetValue(Width);
    WidthNode->SetValue(Width / 2);
    WidthNode->SetValue(Width);


    //根据需要注册设备EventID事件
    DeviceEventDemo DeviceEvent;
    //注册9001设备事件
    Device->GetNodeMap()->RegisterEventCallBack(&DeviceEvent, 0x9001);


    //采集视频
    printf("\r\nD、[Capture Device Stream]\r\n\r\n");
    CaptureStream(Device);

    
    //注销Width节点事件
    WidthNode->UnregisterCallBack(&GenICamNodeEvent);


    //注销9001设备事件
    Device->GetNodeMap()->RegisterEventCallBack(&DeviceEvent, 0x9001);

    
    //关闭连接
    Device->DisConnect();

    
    //注销设备事件
    //设备销毁事件不用注销
    //注册设备连接事件
    Device->UnregisterCallBack(&SDKEvent, OcDeviceEvent::ConnectEvent);
    //注册设备视频流事件
    Device->UnregisterCallBack(&SDKEvent, OcDeviceEvent::StreamEvent);

    
    //关闭并销毁设备
    printf("\r\nE、[Destroy Device]\r\n\r\n");

    SAFE_DELETE(Device);
    ReleaseCard();
    system("pause");
    return 0;
}

