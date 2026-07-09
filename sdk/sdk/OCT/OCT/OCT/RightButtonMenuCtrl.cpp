#include "stdafx.h"
#include "RightButtonMenuCtrl.h"
#include "OCTDlg.h"
#include "DeviceListDlg.h"
#include "DeviceDisplayDlg.h"
#include "DeviceConfigureIPDlg.h"
#include "DeviceNetworkConfigDlg.h"

#define MF_CHECK(f) ((f)? MF_BYCOMMAND : (MF_DISABLED | MF_GRAYED))

#define MENUFLAG_CANCONNECT \
(CanConnect(mIndex))

#define MENUFLAG_CANNOTCONNECT \
(!CanConnect(mIndex))

#define MENUFLAG_CONNECTINT \
(IsConnecting(mIndex))

#define MENUFLAG_DISCONNECTINT \
(!IsConnecting(mIndex))

#define MENUFLAG_STREAMING \
(IsStreaming())

#define MENUFLAG_NOSTREAMING \
(!IsStreaming())

#define MENUFLAG_IPCONFIG \
(IpCanBeConfiguraed())

#define MENUFLAG_WRITEABLE \
(IsWriteable(mIndex))

#define MENUFLAG_ISWINDOWFREE \
(IsWindowFree())

#define MENUFLAG_ISCAPTURING \
(IsCapturing())


RightButtonMenuCtrl::RightButtonMenuCtrl(CWnd* pParent, RightButtonType Type)
{
    mParent = NULL;

    mOCTDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    if (!mOCTDlg)
        return;

    mDeviceListDlg = &mOCTDlg->mDeviceListDlg;
    mDeviceDisplayDlg = &mOCTDlg->mDeviceDisDlg;

    if (Type > DisplayWindowMenu)
        return;

    mType = Type;
    mParent = pParent;
    mMenuID = ID_RBMENU_USERITEM;

    std::vector<Func>().swap(mCommandFuncList);
    std::vector<DeviceStatus>mDeviceStatusList;
}


RightButtonMenuCtrl::~RightButtonMenuCtrl()
{
    std::vector<Func>().swap(mCommandFuncList);
    for (size_t i = 0; i < mDeviceStatusList.size(); i++)
    {
        SAFE_DELETE(mDeviceStatusList[i].Info);
    }
    std::vector<DeviceStatus>().swap(mDeviceStatusList);
}

void RightButtonMenuCtrl::CreateMenu(CPoint MousePoint, size_t Index)
{
#pragma   warning   (   disable   :   4311   ) 
#pragma   warning   (   disable   :   4302   ) 

    if (!mParent)
        return;

    std::vector<DeviceListDlg::DeviceStatus>DeviceList;
    mDeviceListDlg->CloneDeviceList(DeviceList);

    for (size_t i = 0; i < mDeviceStatusList.size(); i++)
    {
        SAFE_DELETE(mDeviceStatusList[i].Info);
    }
    std::vector<DeviceStatus>().swap(mDeviceStatusList);

    for (size_t i = 0; i < DeviceList.size(); i++)
    {
        DeviceStatus Status;
        Status.ItemName = DeviceList[i].ItemName;
        Status.Info = DeviceList[i].Info->CloneDeviceInfo();
        Status.Status = (uint32_t)DeviceList[i].Status;
        mDeviceStatusList.push_back(Status);
    }

    mDeviceListDlg->DestroyDeviceList(DeviceList);

    mMenuID = ID_RBMENU_USERITEM;
    std::vector<Func>().swap(mCommandFuncList);
    mIndex = Index;

    CMenu RBMenu;
    RBMenu.CreatePopupMenu();
    CMenu ConnectMenu;
    ConnectMenu.CreatePopupMenu();

    CreateConnectSubMenu(ConnectMenu);
    RBMenu.AppendMenu(MF_POPUP, (UINT)ConnectMenu.GetSafeHmenu(), _T("Connect"));

    if (RightButtonType::DeviceListMenu == mType)
    {
        RBMenu.EnableMenuItem((UINT)ConnectMenu.GetSafeHmenu(), MF_CHECK(MENUFLAG_DISCONNECTINT));
        AddMenu(RBMenu, _T("DisConnect"), &RightButtonMenuCtrl::DisConnectCmdFunc, MF_CHECK(MENUFLAG_CONNECTINT));
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        RBMenu.EnableMenuItem((UINT)ConnectMenu.GetSafeHmenu(), MF_CHECK(MENUFLAG_DISCONNECTINT&&MENUFLAG_ISWINDOWFREE));
        AddMenu(RBMenu, _T("DisConnect"), &RightButtonMenuCtrl::DisConnectCmdFunc, MF_CHECK(!(MENUFLAG_DISCONNECTINT&&MENUFLAG_ISWINDOWFREE)));
    }
    
    if (MENUFLAG_CONNECTINT)
    {
        RBMenu.AppendMenu(MF_SEPARATOR);

        AddMenu(RBMenu, _T("Start"), &RightButtonMenuCtrl::Start, MF_CHECK(MENUFLAG_NOSTREAMING));
        AddMenu(RBMenu, _T("Stop"), &RightButtonMenuCtrl::Stop, MF_CHECK(MENUFLAG_STREAMING));

        if (RightButtonType::DisplayWindowMenu == mType)
        {
            CMenu ZoomMenu;
            ZoomMenu.CreatePopupMenu();
            CreateZoomSubMenu(ZoomMenu);
            RBMenu.AppendMenu(MF_POPUP, (UINT)ZoomMenu.GetSafeHmenu(), _T("Zoom"));
            RBMenu.EnableMenuItem((UINT)ZoomMenu.GetSafeHmenu(), MF_CHECK(IsZoomEnable()));
            ZoomMenu.DestroyMenu();

            AddMenu(RBMenu, _T("Capture Once"), &RightButtonMenuCtrl::CaptureOnce, MF_CHECK(MENUFLAG_STREAMING));
            AddMenu(RBMenu, _T("Capture Start"), &RightButtonMenuCtrl::CaptureStart, MF_CHECK(!MENUFLAG_ISCAPTURING));
            AddMenu(RBMenu, _T("Capture Stop"), &RightButtonMenuCtrl::CaptureStop, MF_CHECK(MENUFLAG_ISCAPTURING));

        }
    }

    OcDeviceInfo* Info = NULL;

    if (RightButtonType::DeviceListMenu == mType)
    {
        Info = mDeviceStatusList[mIndex].Info;
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        if (mDeviceDisplayDlg->mWindowList[mIndex].Device)
            Info = mDeviceDisplayDlg->mWindowList[mIndex].Device->GetDeviceInfo();
    }

    if (Info && OcDeviceInfo::GigeDevice == Info->GetDeviceType())
    {
        RBMenu.AppendMenu(MF_SEPARATOR);
        AddMenu(RBMenu, _T("Set IP"), &RightButtonMenuCtrl::SetIP, MF_CHECK(MENUFLAG_IPCONFIG));
        AddMenu(RBMenu, _T("Network Configuration"), &RightButtonMenuCtrl::NetworkConfig, MF_CHECK(MENUFLAG_WRITEABLE));
    }

    RBMenu.TrackPopupMenu(TPM_RIGHTBUTTON, MousePoint.x, MousePoint.y, mParent);
    ConnectMenu.DestroyMenu();
    RBMenu.DestroyMenu();


#pragma   warning   (   default   :   4311   ) 
#pragma   warning   (   default   :   4302   ) 

}

void RightButtonMenuCtrl::OnCommand(UINT nID)
{
    UINT Index = nID - ID_RBMENU_USERITEM;
    if (Index >= mCommandFuncList.size())
    {
        return;
    }
    
    if (mCommandFuncList[Index])
        (this->*mCommandFuncList[Index])(nID);
}

void RightButtonMenuCtrl::CreateConnectSubMenu(CMenu &SubMenu)
{
    if (RightButtonType::DeviceListMenu == mType)
    {
        for (size_t i = 0; i < mDeviceDisplayDlg->mWindowList.size(); i++)
        {
            CString Name;
            Name.Format(_T("Window:%d"), i+1);
            SubMenu.AppendMenu(MF_STRING, mMenuID, Name);
            mCommandFuncList.push_back(&RightButtonMenuCtrl::ConnectCmdFunc);

            if (mDeviceDisplayDlg->IsConnecting(i))
                SubMenu.EnableMenuItem(mMenuID, MF_DISABLED | MF_GRAYED);

            mMenuID++;
        }
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        for (size_t i = 0; i < mDeviceStatusList.size(); i++)
        {
            SubMenu.AppendMenu(MF_STRING, mMenuID, mDeviceStatusList[i].ItemName);
            mCommandFuncList.push_back(&RightButtonMenuCtrl::ConnectCmdFunc);

            if (mDeviceStatusList[i].Status == (uint32_t)DeviceListDlg::Connecting)
                SubMenu.EnableMenuItem(mMenuID, MF_DISABLED | MF_GRAYED);

            mMenuID++;
        }
    }

}

void RightButtonMenuCtrl::CreateZoomSubMenu(CMenu & SubMenu)
{
    if (!IsZoomEnable())
        return;

    DlgPicDisplayCtrl *DisCtrl = mDeviceDisplayDlg->mWindowList[mIndex].DisCtrl;

    mZoomStartID = mMenuID;

    SubMenu.AppendMenu(MF_STRING, mMenuID, _T("Suitable Size"));
    SubMenu.CheckMenuItem(mMenuID, DisCtrl->IsSuitableZoom() ? MF_CHECKED : MF_UNCHECKED);
    mCommandFuncList.push_back(&RightButtonMenuCtrl::Zoom);
    mMenuID++;

    SubMenu.AppendMenu(MF_SEPARATOR);

    double TmpZoom = 1.0;
    for (int i = 0; i < 4; i++, TmpZoom *= 2.0)
    {
        CString Item;
        Item.Format(_T("x%.01f"), TmpZoom);
        SubMenu.AppendMenu(MF_STRING, mMenuID, Item);
        SubMenu.CheckMenuItem(mMenuID, DisCtrl->GetZoom() == TmpZoom ? MF_CHECKED : MF_UNCHECKED);
        mCommandFuncList.push_back(&RightButtonMenuCtrl::Zoom);
        mMenuID++;
    }
}

void RightButtonMenuCtrl::AddMenu(CMenu &SubMenu, CString MenuName, Func CommandFunc, UINT Flag)
{
    SubMenu.AppendMenu(MF_STRING, mMenuID, MenuName);
    mCommandFuncList.push_back(CommandFunc);
    SubMenu.EnableMenuItem(mMenuID, Flag);
    mMenuID++;
}

bool RightButtonMenuCtrl::IsConnecting(size_t Index)
{
    if (RightButtonType::DeviceListMenu == mType)
    {
        return mDeviceStatusList[Index].Status == (uint32_t)DeviceListDlg::Connecting;
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        return mDeviceDisplayDlg->IsConnecting(Index);
    }
    else
        return false;
}

bool RightButtonMenuCtrl::CanConnect(size_t Index)
{
    if (RightButtonType::DeviceListMenu == mType)
    {
        return mDeviceStatusList[Index].Status == (uint32_t)DeviceListDlg::CanConnect;
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        return mDeviceDisplayDlg->IsFree(Index);
    }
    else
        return false;
}

bool RightButtonMenuCtrl::IsStreaming()
{
    return mDeviceDisplayDlg->IsStreaming(GetWindowID());
}

bool RightButtonMenuCtrl::IpCanBeConfiguraed()
{
    OcGigeDeviceInfo *Info;

    if (RightButtonType::DeviceListMenu == mType)
    {
        Info = dynamic_cast<OcGigeDeviceInfo*>(mDeviceStatusList[mIndex].Info);
    }
    else
        return false;

    if (!Info)
        return false;

    if (Info->IsDMZMode())
        return false;

    OcDeviceInfo::OcAccessMode Mode = Info->GetDeviceAccessMode();

    return (OcDeviceInfo::Free == Mode || OcDeviceInfo::Unknow == Mode);
}

bool RightButtonMenuCtrl::IsWriteable(size_t Index)
{
    if (!IsConnecting(Index))
        return false;

    OcDeviceInfo *Info;
    if (RightButtonType::DeviceListMenu == mType)
    {
        Info = mDeviceStatusList[Index].Info;
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        OcDevice* Device = mDeviceDisplayDlg->mWindowList[Index].Device;
        if (!Device)
            return false;
        Info = Device->GetDeviceInfo();
    }
    else
        return false;

    OcDeviceInfo::OcAccessMode Mode = Info->GetDeviceAccessMode();

    return (OcDeviceInfo::ReadOnly != Mode);
}

bool RightButtonMenuCtrl::IsWindowFree()
{
    if (RightButtonType::DeviceListMenu == mType)
    {
        return false;
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        return mDeviceDisplayDlg->IsFree(mIndex);
    }

    return false;
}

bool RightButtonMenuCtrl::IsCapturing()
{
    if (RightButtonType::DeviceListMenu == mType)
    {
        return false;
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        return mDeviceDisplayDlg->mWindowList[mIndex].DisCtrl->IsCapturing();
    }

    return false;
}



size_t RightButtonMenuCtrl::GetWindowID()
{
    size_t WindowID = -1;

    if (RightButtonType::DeviceListMenu == mType)
    {
        WindowID = mDeviceDisplayDlg->GetWindowIDFromInfo(mDeviceStatusList[mIndex].Info);
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        WindowID = mIndex;
    }

    return WindowID;
}

bool RightButtonMenuCtrl::IsZoomEnable()
{
    if (RightButtonType::DisplayWindowMenu != mType)
        return false;

    if (!mDeviceDisplayDlg->mWindowList[mIndex].DisCtrl)
        return false;

    return mDeviceDisplayDlg->mWindowList[mIndex].DisCtrl->IsZoomEffect();
}

void RightButtonMenuCtrl::ConnectCmdFunc(UINT nID)
{
    size_t Index = nID - ID_RBMENU_USERITEM;

    if (RightButtonType::DeviceListMenu == mType)
    {
        mDeviceDisplayDlg->CreateAndConnectDevice(Index, mDeviceStatusList[mIndex].Info
        , mDeviceStatusList[mIndex].ItemName);
    }
    else if (RightButtonType::DisplayWindowMenu == mType)
    {
        mDeviceDisplayDlg->CreateAndConnectDevice(mIndex, mDeviceStatusList[Index].Info
        , mDeviceStatusList[Index].ItemName);
    }
}

void RightButtonMenuCtrl::DisConnectCmdFunc(UINT nID)
{
    Stop(nID);
    mDeviceDisplayDlg->DisConnect(GetWindowID());
}

void RightButtonMenuCtrl::Start(UINT nID)
{
    mDeviceDisplayDlg->StartVideoStream(GetWindowID());
}

void RightButtonMenuCtrl::Stop(UINT nID)
{
    mDeviceDisplayDlg->StopVideoStream(GetWindowID());
}

void RightButtonMenuCtrl::SetIP(UINT nID)
{
    DeviceConfigureIPDlg dlg(mParent, mDeviceStatusList[mIndex].Info);
    dlg.DoModal();
}

void RightButtonMenuCtrl::NetworkConfig(UINT nID)
{
    OcGigeDevice* Device = dynamic_cast<OcGigeDevice*>(mDeviceDisplayDlg->mCurSelWindow.Device);    
    if (!Device)
    {
        CreateAttentionBox(_T("Device is Invalid."));
        return ;
    }
    DeviceNetworkConfigDlg dlg(mParent, Device);
    dlg.DoModal();
}

void RightButtonMenuCtrl::Zoom(UINT nID)
{
    UINT ID = nID - mZoomStartID;

    if (!IsZoomEnable())
        return;

    if (0 == ID)
        mDeviceDisplayDlg->mCurSelWindow.DisCtrl->SetSuitableZoom();
    else
        mDeviceDisplayDlg->mCurSelWindow.DisCtrl->SetZoom(pow(2.0, ID-1));
}

void RightButtonMenuCtrl::CaptureStart(UINT nID)
{
    mDeviceDisplayDlg->mCurSelWindow.DisCtrl->CaptureStart();
}

void RightButtonMenuCtrl::CaptureStop(UINT nID)
{
    mDeviceDisplayDlg->mCurSelWindow.DisCtrl->CaptureStop();
}

void RightButtonMenuCtrl::CaptureOnce(UINT nID)
{
    mDeviceDisplayDlg->mCurSelWindow.DisCtrl->CaptureOnce();
}


