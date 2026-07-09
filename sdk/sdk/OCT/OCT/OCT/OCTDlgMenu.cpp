#include "stdafx.h"
#include"OCTDlg.h"
#include "resource.h"
#include "FileTransferDlg.h"
#include "DebugCommunicationDlg.h"
#include "DeviceSelectDlg.h"
#include "OcImageConver.h"
#include "MenuSettingDlg.h"
#include "DeviceCaptureDlg.h"

#include <fstream>
using namespace std;

#define MENUFLAG_CONNECT \
(Connecting? MF_BYCOMMAND : (MF_DISABLED | MF_GRAYED))

#define MENUFLAG_CONNECTWITHOUTSTREAM \
(ConnectWithOutStream? MF_BYCOMMAND : (MF_DISABLED | MF_GRAYED))

#define MENUFLAG_ISPENABLE \
(mDeviceDisDlg.mCurSelWindow.DisCtrl? MF_BYCOMMAND : (MF_DISABLED | MF_GRAYED))


void COCTDlg::OnInitMenu(CMenu* pMenu)
{
    CDialog::OnInitMenu(pMenu);

    MenuControlWindowRefresh();
    MenuControlFrameRateRefresh();

    mMenuMain.CheckMenuItem(ID_CONTROL_AUTOCONNECT, 
        (mDeviceDisDlg.IsAutoConnect()? (MF_BYCOMMAND | MF_CHECKED) : (MF_BYCOMMAND | MF_UNCHECKED)));

    bool Connecting = false;
    bool ConnectWithOutStream = false;
    for (size_t i = 0; i < mDeviceDisDlg.mWindowList.size(); i++)
    {
        if (mDeviceDisDlg.IsConnecting(i))
        {
            Connecting = true;
            if (!mDeviceDisDlg.IsStreaming(i))
                ConnectWithOutStream = true;
        }
    }

    mMenuMain.EnableMenuItem(ID_CONTROL_FILETRANSFER, MENUFLAG_CONNECTWITHOUTSTREAM);
    mMenuMain.EnableMenuItem(ID_CONTROL_DEBUGCOMMUNICATION, MENUFLAG_CONNECT);
    mMenuMain.EnableMenuItem(ID_CONTROL_SAVEXMLFILE, MENUFLAG_CONNECT);
    mMenuMain.EnableMenuItem(ID_CONTROL_CAPTUREOPTION, MENUFLAG_CONNECT);

    mMenuMain.EnableMenuItem(ID_BAYER_NORMAL, MENUFLAG_ISPENABLE);
    mMenuMain.EnableMenuItem(ID_BAYER_VARIABLENUMBEROFGRADIENTS, MENUFLAG_ISPENABLE);
    mMenuMain.EnableMenuItem(ID_BAYER_EDGE, MENUFLAG_ISPENABLE);

#ifdef CAPTURECARD_ENABLE
    mMenuMain.EnableMenuItem(ID_CONTROL_CAPTURECARDSETTING, MF_BYCOMMAND);
#else
    mMenuMain.EnableMenuItem(ID_CONTROL_CAPTURECARDSETTING, MF_DISABLED | MF_GRAYED);
#endif // CAPTURECARD_ENABLE


    // TODO: 在此处添加消息处理程序代码
}

void COCTDlg::OnMenuControlWindows_1()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetWindowCount(1);
}


void COCTDlg::OnMenuControlWindows_2()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetWindowCount(2);
}


void COCTDlg::OnMenuControlWindows_4()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetWindowCount(4);
}


void COCTDlg::MenuControlWindowRefresh()
{
    size_t Count = mDeviceDisDlg.GetWindowCount();

    mMenuMain.CheckMenuItem(ID_WINDOWS_1, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_WINDOWS_2, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_WINDOWS_4, MF_BYCOMMAND | MF_UNCHECKED);

    if (1 == Count)
        mMenuMain.CheckMenuItem(ID_WINDOWS_1, MF_BYCOMMAND | MF_CHECKED);
    else if (2 == Count)
        mMenuMain.CheckMenuItem(ID_WINDOWS_2, MF_BYCOMMAND | MF_CHECKED);
    else if (4 == Count)
        mMenuMain.CheckMenuItem(ID_WINDOWS_4, MF_BYCOMMAND | MF_CHECKED);


    mMenuMain.CheckMenuItem(ID_BAYER_NORMAL, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_BAYER_VARIABLENUMBEROFGRADIENTS, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_BAYER_EDGE, MF_BYCOMMAND | MF_UNCHECKED);

    DlgPicDisplayCtrl* CurSelDisDlg = mDeviceDisDlg.mCurSelWindow.DisCtrl;
    if (CurSelDisDlg)
    {
        OcImageConverParam::BayerCFAMode CFAMode = CurSelDisDlg->mIspParam->GetBayerCFAMode();
        if (OcImageConverParam::BayerCFA_Normal == CFAMode)
            mMenuMain.CheckMenuItem(ID_BAYER_NORMAL, MF_BYCOMMAND | MF_CHECKED);
        else if (OcImageConverParam::BayerCFA_VNG == CFAMode)
            mMenuMain.CheckMenuItem(ID_BAYER_VARIABLENUMBEROFGRADIENTS, MF_BYCOMMAND | MF_CHECKED);
        else if (OcImageConverParam::BayerCFA_EA == CFAMode)
            mMenuMain.CheckMenuItem(ID_BAYER_EDGE, MF_BYCOMMAND | MF_CHECKED);
    }
}

void COCTDlg::MenuControlFrameRateRefresh()
{
    double rate = mDeviceDisDlg.GetFrameRate();

    mMenuMain.CheckMenuItem(ID_FRAMERATE_30HZ, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_FRAMERATE_60HZ, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_FRAMERATE_1HZ, MF_BYCOMMAND | MF_UNCHECKED);
    mMenuMain.CheckMenuItem(ID_FRAMERATE_0HZ, MF_BYCOMMAND | MF_UNCHECKED);

    if (30.0 == rate)
        mMenuMain.CheckMenuItem(ID_FRAMERATE_30HZ, MF_BYCOMMAND | MF_CHECKED);
    else if (60.0 == rate)
        mMenuMain.CheckMenuItem(ID_FRAMERATE_60HZ, MF_BYCOMMAND | MF_CHECKED);
    else if (1.0 == rate)
        mMenuMain.CheckMenuItem(ID_FRAMERATE_1HZ, MF_BYCOMMAND | MF_CHECKED);
    else if (0.0 == rate)
        mMenuMain.CheckMenuItem(ID_FRAMERATE_0HZ, MF_BYCOMMAND | MF_CHECKED);
}

void COCTDlg::OnFramerate30hz()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetFrameRate(30.0);
}


void COCTDlg::OnFramerate60hz()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetFrameRate(60.0);
}

void COCTDlg::OnFramerate1hz()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetFrameRate(1.0);
}

void COCTDlg::OnFramerate0hz()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetFrameRate(0.0);
}

void COCTDlg::OnControlFiletransfer()
{
    // TODO: 在此添加命令处理程序代码
    FileTransferDlg Dlg;
    Dlg.DoModal();
}



void COCTDlg::OnControlDebugcommunication()
{
    // TODO: 在此添加命令处理程序代码
    if (!mDebugDlg)
    {
        mDebugDlg = new DebugCommunicationDlg(this);
    }

    if (IsWindow(mDebugDlg->m_hWnd))
    {
        mDebugDlg->SetFocus();
        return;
    }

    DeviceSelectDlg *SelDlg = DeviceSelectDlg::CreateDeviceSelDlg(mDebugDlg, DeviceSelectDlg::NoCareStream);
    if (!SelDlg)
        return;
    mDebugDlg->mDeviceSelDlg = SelDlg;

    //删除GetDesktopWindow()，如果打开会低概率在Debug菜单挂死
    mDebugDlg->Create(IDD_DIALOG_DEBUG_COMMUNICATION);//, GetDesktopWindow());
    mDebugDlg->ShowWindow(SW_SHOWNORMAL);
    mDebugDlg->SetFocus();

}


void COCTDlg::OnControlSavexmlfile()
{
    // TODO: 在此添加命令处理程序代码
    DeviceSelectDlg* Dlg = DeviceSelectDlg::CreateDeviceSelDlg(NULL, DeviceSelectDlg::NoCareStream);
    if (!Dlg)
        return;
    
    OcDevice* Device = Dlg->mSelectWindow.Device;

    CString filter;
    if (OcDevice::ZipCompression == Device->GetXMLFileType())
        filter = _T("Zip (*.zip)|*.zip|ALL (*.*)|*.*||");
    else if (OcDevice::Uncompression == Device->GetXMLFileType())
        filter = _T("XML (*.xml)|*.xml|ALL (*.*)|*.*||");
    else
    {
        SAFE_DELETE(Dlg);
        return;
    }

    BOOL isOpen = FALSE;     //是否打开(否则为保存)  
    CString defaultDir = _T("");   //默认打开的文件路径  
    CString fileName = _T("");         //默认打开的文件名  
    CFileDialog openFileDlg(isOpen, defaultDir, fileName, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, NULL);
    INT_PTR result = openFileDlg.DoModal();
    CString filePath;
    if (result == IDOK)
        filePath = openFileDlg.GetPathName();
    else
    {
        SAFE_DELETE(Dlg);
        return;
    }

    if (!Dlg->mSelectWindow.Device)
    {
        CreateAttentionBox(_T("Save file error!!"));
        SAFE_DELETE(Dlg);
        return;
    }

    fstream XMLFile(filePath, ios::out | ios::binary);
    if (XMLFile.is_open())
    {
        XMLFile.clear();
        XMLFile.write((const char*)Device->GetXMLFileBuffer(), Device->GetXMLFileSize());
        XMLFile.close();
        CreateAttentionBox(_T("Save xml file success!!"), _T("Success"), MB_ICONASTERISK | MB_OK);
    }
    else
        CreateAttentionBox(_T("Save file error!!"));

    SAFE_DELETE(Dlg);
}


void COCTDlg::OnControlAutoconnect()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.SetAutoConnectEnable(!mDeviceDisDlg.IsAutoConnect());
}


void COCTDlg::OnBayerNormal()
{
    // TODO: 在此添加命令处理程序代码
    DlgPicDisplayCtrl* CurSelDisDlg = mDeviceDisDlg.mCurSelWindow.DisCtrl;
    if (CurSelDisDlg)
        CurSelDisDlg->mIspParam->SetBayerCFAMode(OcImageConverParam::BayerCFA_Normal);
}


void COCTDlg::OnBayerVariablenumberofgradients()
{
    // TODO: 在此添加命令处理程序代码
    DlgPicDisplayCtrl* CurSelDisDlg = mDeviceDisDlg.mCurSelWindow.DisCtrl;
    if (CurSelDisDlg)
        CurSelDisDlg->mIspParam->SetBayerCFAMode(OcImageConverParam::BayerCFA_VNG);
}


void COCTDlg::OnBayerEdge()
{
    // TODO: 在此添加命令处理程序代码
    DlgPicDisplayCtrl* CurSelDisDlg = mDeviceDisDlg.mCurSelWindow.DisCtrl;
    if (CurSelDisDlg)
        CurSelDisDlg->mIspParam->SetBayerCFAMode(OcImageConverParam::BayerCFA_EA);
}

void COCTDlg::OnControlSetting()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceDisDlg.mIniSetting.DoModal();
}

void COCTDlg::OnControlCrossnetworksetting()
{
    // TODO: 在此添加命令处理程序代码
    mDeviceListDlg.OpenCrossNetworkSettingDlg();
}


void COCTDlg::OnControlCaptureoption()
{
    // TODO: 在此添加命令处理程序代码
    DeviceCaptureDlg CaptureDlg;
    CaptureDlg.DoModal();
}

void COCTDlg::OnControlCapturecardsetting()
{
    // TODO: 在此添加命令处理程序代码
    mCardDlg->CenterWindow();
    mCardDlg->ShowWindow(SW_SHOWNORMAL);
    mCardDlg->SetFocus();
    EnableWindow(0);
}
