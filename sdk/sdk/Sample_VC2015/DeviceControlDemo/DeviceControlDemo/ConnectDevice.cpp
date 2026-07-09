#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "OcDevice.h"

const char* GenICamNodeName[] =
{
    "SensorWidth",
    "SensorHeight",
    "Width",
    "Height",
    "PixelFormat",
};

//连接设备示例，GenICam属性操作示例
void ConnectDevice(OcDevice* Device)
{
    if (!Device)
    {
        printf("\r\n    Device Create Error!!\r\n\r\n");
        return;
    }

    //设备连接
    OcResult Result = Device->Connect();
    if (Result.IsFail())
    {
        printf("\r\n    %s\r\n", Result.GetDetailDescription().GetChar());
        return;
    }

    printf("\r\n    Successfully Connected Device.\r\n");

    //GenICam操作
    //获取XML文件解析结构map
    OcGenINodeMap* NodeMap = Device->GetNodeMap();
    
    //设置GenICam的Width属性
    OcGenIInteger* WidthNode = NodeMap->GetIntegerReg("Width");
    if (WidthNode)
    {
        int64_t Width;
        WidthNode->GetValue(Width);
        //Width = 1280;
        WidthNode->SetValue(Width);
    }

    //设置GenICam的Height属性
    OcGenIInteger* HeightNode = NodeMap->GetIntegerReg("Height");
    if (HeightNode)
    {
        int64_t Height;
        HeightNode->GetValue(Height);
        //Height = 720;
        HeightNode->SetValue(Height);
    }

    printf("\r\n\r\n    GenICam XML Message:\r\n\r\n");

    OcGenINode* Node;
    for (int i = 0; i < sizeof(GenICamNodeName) / sizeof(char*); i++)
    {
        //以属性名称获取节点结构
        Node = NodeMap->GetNode(GenICamNodeName[i]);
        if (!Node)
            continue;
        
        //获取节点数值，以字符串形式显示
        printf("%*s = %s\r\n", 20, GenICamNodeName[i], Node->ToString().GetChar());
    }

    printf("\r\n");


}
