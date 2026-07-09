#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "OcDevice.h"
#include "OcDeviceDiscovery.h"

//从采集卡获取设备列表
void GetDeviceListFromCard(std::vector<OcDeviceInfo*>&List);


//发现设备示例-----1）扫描设备；2）发现设备后打印所有设备列表；3）从设备列表中 选择需要 连接的设备，并返回设备信息指针。 
OcDeviceInfo* FindDevice()
{
    OcDeviceDiscovery Discovery;
    int Count = 0;

    //跨网镜像IP存入下面链表中，配置到SDK里
    /*如果不跨网，此处可考虑删除(跨网时 才是必须 项) */
    std::vector<OcString>IPList;
    IPList.push_back("169.254.100.100");
    Discovery.SetCrossNetworkIPList(IPList);

    //与采集卡相连接的设备
    std::vector<OcDeviceInfo*>DeviceListFromCaptureCard;

    while (1)
    {
        // 调用发现设备的接口
        Discovery.Find();

        //从采集卡获取设备列表
        GetDeviceListFromCard(DeviceListFromCaptureCard);

        //根据发现结果 做相应处理, 例如：此处 发现设备后 就 退出扫描状态。
        if (Discovery.GetDeviceCount() || DeviceListFromCaptureCard.size())
            break;

        printf("\r    Searching");
        for (int i = 0; i < 10; i++)
        {
            if (i <= Count)
                printf(".");
            else
                printf(" ");
        }

        Count++;
        Count %= 10;
        Sleep(1000);
    }

    // 打印发现的所有设备列表
    printf("\r    Device List:                       \r\n\r\n");

    for (size_t i = 0; i < Discovery.GetDeviceCount(); i++)
    {
        printf("        %d) %s\r\n", (int)i, Discovery.GetDeviceInfo(i)->GetDeviceName().GetChar());
    }

    for (size_t i = 0; i < DeviceListFromCaptureCard.size(); i++)
    {
        printf("        %d) %s --- From capture card\r\n", (int)(Discovery.GetDeviceCount()+i), DeviceListFromCaptureCard[i]->GetDeviceName().GetChar());
    }

    // 从发现列表中选择 连接的设备ID
    printf("\r\n    Please enter the ID:");

    char Input[16];
    scanf_s("%s", Input, 16);
    printf("\r\n");
    int ID = atoi(Input);
    if (ID >= Discovery.GetDeviceCount() + DeviceListFromCaptureCard.size())
        return NULL;

    OcDeviceInfo* Info;

    if (ID >= Discovery.GetDeviceCount())
        Info = DeviceListFromCaptureCard[ID - Discovery.GetDeviceCount()]->CloneDeviceInfo();
    else
        //函数退出后OcDeviceDiscovery回收OcDeviceInfo，所以要克隆一份
        Info = Discovery.GetDeviceInfo(ID)->CloneDeviceInfo();

    printf("\r\n    Device Information:\r\n\r\n");

    printf("%*s = %s\r\n", 24, "ManufacturerName", Info->GetManufacturerName().GetChar());
    printf("%*s = %s\r\n", 24, "ModelName", Info->GetModelName().GetChar());
    printf("%*s = %s\r\n", 24, "FamilyName", Info->GetFamilyName().GetChar());
    printf("%*s = %s\r\n", 24, "DeviceVersion", Info->GetDeviceVersion().GetChar());
    printf("%*s = %s\r\n", 24, "ManufacturerInfo", Info->GetManufacturerInfo().GetChar());
    printf("%*s = %s\r\n", 24, "SerialNumber", Info->GetSerialNumber().GetChar());

    printf("\r\n\r\n\r\n");

    for (size_t i = 0; i < DeviceListFromCaptureCard.size(); i++)
    {
        //从采集卡获取的设备信息列表在使用完后要释放资源
        delete DeviceListFromCaptureCard[i];
    }

    return Info;
}

