#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "OcCaptureCard.h"
#include "OcCaptureCardDiscovery.h"

OcCaptureCard * g_CardHandle = NULL;

//发现并占用系统中的采集卡
void FindAndOccupyCard()
{
	//采集卡发现类，用于发现系统中采集卡
	OcCaptureCardDiscovery CardDiscovery;

	//发现采集卡
	CardDiscovery.FindCaptureCard();

	if (0 == CardDiscovery.GetCaptureCardCount())
		return;

	//查询系统中采集卡的数量
	printf("[Find Capture Card]\r\n\r\n");
	printf("    The number of capture cards found : %d\r\n\r\n", (int)CardDiscovery.GetCaptureCardCount());

	//尝试占用采集卡
	g_CardHandle = OcCaptureCard::CreateCaptureCardControl(CardDiscovery.GetCaptureCardInfo(0));
	if (!g_CardHandle)
	{
		printf("    Occupy card error.\r\n\r\n");
		return;
	}

    printf("    Occupy card success.\r\n\r\n");

    
    //采集卡信息打印
    printf("    Card Information:.\r\n");
    OcCaptureCardInfo * Info = g_CardHandle->GetCardInfo();
    printf("                Name = %s\r\n", Info->GetCardName().GetChar());
    printf("        DriverVesion = %s\r\n\r\n", Info->GetDriverVesion().GetChar());


    //采集卡各个端口信息打印
    printf("    Interface Information:.\r\n");
    std::vector<OcCardInterface*>InterfaceList;
    g_CardHandle->GetInterfaceList(InterfaceList);
    OcGenINodeMap * ControlXmlMap = g_CardHandle->GetNodeMap();

    for (size_t i = 0; i < InterfaceList.size(); i++)
    {
        printf("        Interface %d:\r\n", (int)i);
        ControlXmlMap->SetEnumRegValue("Selector", (int64_t)i);
        printf("            DHCPEnable = %s\r\n", ControlXmlMap->GetNode("DHCPEnable")->ToString().GetChar());
        printf("                    IP = %s\r\n", ControlXmlMap->GetNode("IP")->ToString().GetChar());
        printf("                  Mask = %s\r\n", ControlXmlMap->GetNode("Mask")->ToString().GetChar());
        printf("               Gateway = %s\r\n", ControlXmlMap->GetNode("Gateway")->ToString().GetChar());
        printf("                   MAC = %s\r\n", ControlXmlMap->GetNode("MAC")->ToString().GetChar());
        printf("                   Mtu = %s\r\n", ControlXmlMap->GetNode("Mtu")->ToString().GetChar());
        printf("\r\n");
    }

    OcGenIRegister * Register = dynamic_cast<OcGenIRegister*>(ControlXmlMap->GetNode("TransferDownBuffer"));
    if (!Register)
    {
        printf("    Get TransferDownBuffer Node error.\r\n\r\n");
        return;
    }

    //设置
    //Register->Set();

    //获取
    //Register->Get();
}

//释放采集卡
void ReleaseCard()
{
    if (!g_CardHandle)
        return;

    OcCaptureCard::DeleteCaptureCard(g_CardHandle);
    g_CardHandle = NULL;
}

//获取采集卡发现的设备列表
void GetDeviceListFromCard(std::vector<OcDeviceInfo*>&List)
{
    if (!g_CardHandle)
        return;

    g_CardHandle->GetDeviceInfoList(List);
}

//创建设备
//注意：采集卡发现的设备必须用该接口创建设备
OcDevice * CreateDeviceFromCard(OcDeviceInfo * Info)
{
    if (!g_CardHandle)
        return NULL;

    return g_CardHandle->CreateDevice(Info);
}
