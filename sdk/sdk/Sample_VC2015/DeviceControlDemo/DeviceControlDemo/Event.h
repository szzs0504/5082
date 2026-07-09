#pragma once

#include "OcDevice.h"

//SDK事件回调示例类
class SDKEventDemo : public OcDeviceEvent
{
public:
    SDKEventDemo() {}
    virtual ~SDKEventDemo() {}

    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent* Event);
};


//GenICam节点失效事件回调示例类
class GenICamNodeEventDemo : public OcGenINodeCallBack
{
public:
    GenICamNodeEventDemo() {}
    virtual ~GenICamNodeEventDemo() {}

    void OnNodeUpdata(OcDevice *SDevice, OcGenINode* SNode);
};

//设备EventID事件回调示例类
class DeviceEventDemo : public OcGenIEventCallBack
{
public:
    DeviceEventDemo() {}
    virtual ~DeviceEventDemo() {}

    void OnGenICamEvent(OcDevice *SDevice, EventParam Event);
};
