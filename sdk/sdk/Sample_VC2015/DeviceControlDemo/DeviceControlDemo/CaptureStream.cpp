#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <iostream>
#include <conio.h>
using namespace std;

#include "OcGigeDevice.h"
#include "OcU3VDevice.h"
#include "OcStreamImage.h"

HANDLE gHandle = NULL;
bool gHandleEnable = false;

DWORD WINAPI StreamPipeLine(LPVOID lpParam)
{
    OcStream* Stream = (OcStream*)lpParam;
    OcResult Result;
    OcStreamBuffer* Buffer;

    while (gHandleEnable)
    {
        //获取一帧缓存，2秒超时退出
        Result = Stream->RetrieveBuffer(&Buffer, 2000);
        if (Result.IsFail())
        {
            printf("r\n    Retrieve Buffer Error: %s\r\n", Result.GetDetailDescription().GetChar());
            break;
        }

        //Buffer为缓冲基类，对于Image类型需要转换成OcStreamImage;
        OcStreamImage* Image = dynamic_cast<OcStreamImage*>(Buffer);

        //流的Block ID
        //Image->GetBlockID();

        //Image流的时间戳
        //Image->GetTimeStamp();

        //Image流的Payload Data
        //Image->GetPayloadData();

        //其它接口可以参考OcStreamImage的成员函数

        printf("    Receive Stream Buffer Count : %d\r", (int)Stream->GetStreamFrameCounter());

        //用完要归还缓冲
        Stream->QueueBuffer(Image);
    }

    gHandle = NULL;

    return 0;
}

//采集视频示例
void CaptureStream(OcDevice* Device)
{
    if (!Device)
        return;

    if (!Device->IsConnecting())
    {
        printf("\r\n    Device not connected!!\r\n\r\n");
        return;
    }

    OcResult Result;

    //1.[打开视频通道]----------------------------------------------------------
    //PS:视频通道在设备的派生类中实现的，所以要先区分是U3V设备还是Gige设备
    if (OcDeviceInfo::GigeDevice == Device->GetDeviceType())
    {
        //Gige设备
        OcGigeDevice* GigeDevice = dynamic_cast<OcGigeDevice*>(Device);
        Result = GigeDevice->CreateAndOpenStream(0, OcString(), 0, 0, 128);
        if (Result.IsFail())
        {
            printf("\r\n    Gige Device Open Stream Error: %s!!\r\n\r\n", Result.GetDetailDescription().GetChar());
            return;
        }
    }
    else if (OcDeviceInfo::U3VDevice == Device->GetDeviceType())
    {
        //U3V设备
        OcU3VDevice* GigeDevice = dynamic_cast<OcU3VDevice*>(Device);
        Result = GigeDevice->CreateAndOpenStream();
        if (Result.IsFail())
        {
            printf("\r\n    U3V Device Open Stream Error:%s!!\r\n\r\n", Result.GetDetailDescription().GetChar());
            return;
        }
    }
    else
    {
        printf("\r\n    Unknow Device Type!!\r\n\r\n");
        return;
    }

    //获取AcquisitionStart属性句柄
    OcGenICommand* StartCommand = Device->GetNodeMap()->GetCommandReg("AcquisitionStart");
    if (!StartCommand)
    {
        printf("\r\n    Have No AcquisitionStart Command!!\r\n\r\n");
        return;
    }

    //获取AcquisitionStop属性句柄
    OcGenICommand* StopCommand = Device->GetNodeMap()->GetCommandReg("AcquisitionStop");
    if (!StopCommand)
    {
        printf("\r\n    Have No AcquisitionStop Command!!\r\n\r\n");
        return;
    }

    //2.[获取视频流句柄]----------------------------------------------------------
    OcStream* Stream = Device->GetStream();

    //视频流建议 用户自己创立独立线程进行接收
    printf("\r\n    Create Stream PipeLine Thread!!\r\n");
    printf("    Press ESC to exit.\r\n\r\n");
    gHandleEnable = true;
    gHandle = CreateThread(NULL, 0, StreamPipeLine, Stream, 0, NULL);

    //3.[执行AcquisitionStart触发设备端出视频流]-----------------------------------
    StartCommand->Execute();

    //4.[停止用户自己创建的采集线程] 按ESC键退出------------------------------------
    while (_getch() != 27 && gHandle != NULL);

    //关闭PipeLine线程
    gHandleEnable = false;
    while (gHandle)
        Sleep(1);

    //5.[执行AcquisitionStop关闭设备端视频流]----(注意！！ 退出时 务必调用AcquisitionStop接口，否则设备可能一直处于Start状态、不允许重新Start )-----------------
    StopCommand->Execute();

    //6.[关闭创建的视频通道]--------------------------------------------------------
    printf("\r\n\r\n    Close Stream PipeLine Thread!!\r\n\r\n");
    Device->CloseAndFreeStream();
}
