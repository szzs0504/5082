#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "Event.h"

void SDKEventDemo::OnDeviceEvent(OcDevice * Device, OcDeviceEvent * Event)
{
    if (OcDeviceEvent::DeviceDestroyEvent == Event->GetEventType())
    {
        //设备销毁事件回调
        printf("    [SDK Event Message: Device destroy.]\r\n");
    }
    else if (OcDeviceEvent::ConnectEvent == Event->GetEventType())
    {
        OcDeviceConnectEvent *ConnectEvent = dynamic_cast<OcDeviceConnectEvent*>(Event);
        if (OcDeviceConnectEvent::ConnectedEvent == ConnectEvent->GetConnectEventType())
        {
            //设备连接事件回调
            printf("    [SDK Event Message: Connect device.]\r\n");
        }
        else if (OcDeviceConnectEvent::DisConnectEvent == ConnectEvent->GetConnectEventType())
        {
            //设备关闭连接事件回调
            printf("    [SDK Event Message: Disconnect device.]\r\n");
        }
        else if (OcDeviceConnectEvent::ConnectLostEvent == ConnectEvent->GetConnectEventType())
        {
            //设备丢失事件回调
            printf("    [SDK Event Message: Connect lost.]\r\n");
        }
    }
    else if (OcDeviceEvent::StreamEvent == Event->GetEventType())
    {
        OcDeviceStreamEvent *StreamEvent = dynamic_cast<OcDeviceStreamEvent*>(Event);
        if (OcDeviceStreamEvent::StreamOpenEvent == StreamEvent->GetStreamEventType())
        {
            //创建视频流事件回调
            printf("    [SDK Event Message: Open stream.]\r\n");
        }
        else if (OcDeviceStreamEvent::StreamCloseEvent == StreamEvent->GetStreamEventType())
        {
            //关闭视频流事件回调
            printf("    [SDK Event Message: Close stream.]\r\n");
        }
    }
}

void GenICamNodeEventDemo::OnNodeUpdata(OcDevice * SDevice, OcGenINode * SNode)
{
    printf("    [GenICam Node Event Message: \"%s\" change to \"%s\"]\r\n"
        , SNode->GetName().GetChar(), SNode->ToString().GetChar());
}

void DeviceEventDemo::OnGenICamEvent(OcDevice * SDevice, EventParam Event)
{
    printf("    [Device Event Message:EventID = 0x%04X]\r\n", Event.EventId);
}

