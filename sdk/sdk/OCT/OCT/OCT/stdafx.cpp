
// stdafx.cpp : 只包括标准包含文件的源文件
// OCT.pch 将作为预编译头
// stdafx.obj 将包含预编译类型信息

#include "stdafx.h"
#include "OcDevice.h"
#include "OcGigeDeviceInfo.h"

bool IsSameDevice(OcDeviceInfo * DeviceInfo1, OcDeviceInfo * DeviceInfo2)
{
    if (OcDeviceInfo::GigeDevice == DeviceInfo1->GetDeviceType())
    {
        OcGigeDeviceInfo * GigeInfo1 = dynamic_cast<OcGigeDeviceInfo*>(DeviceInfo1);
        OcGigeDeviceInfo * GigeInfo2 = dynamic_cast<OcGigeDeviceInfo*>(DeviceInfo2);
        if (!GigeInfo1 || !GigeInfo2)
            return false;

        return ((GigeInfo1->GetLocalIP() == GigeInfo2->GetLocalIP()) && (*DeviceInfo1 == *DeviceInfo2));
    }
    else
        return *DeviceInfo1 == *DeviceInfo2;
}
