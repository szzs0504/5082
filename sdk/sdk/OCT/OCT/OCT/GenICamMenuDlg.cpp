// GenICamMenuDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "GenICamMenuDlg.h"
#include "afxdialogex.h"
#include "OCTDlg.h"
#include "DeviceDisplayDlg.h"

// GenICamMenuDlg 对话框

IMPLEMENT_DYNAMIC(GenICamMenuDlg, CDialog)

GenICamMenuDlg::GenICamMenuDlg(CWnd* pParent /*=NULL*/, OcDevice* Device)
    : GenICamDlg(this)
{
    mDevice = Device;

    mOCTDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());

    if (mDevice)
    {
        mDevice->RegisterCallBack(this, OcDeviceEvent::ConnectEvent);
        mDevice->RegisterCallBack(this, OcDeviceEvent::StreamEvent);
    }
}

GenICamMenuDlg::~GenICamMenuDlg()
{
    if (mDevice)
    {
        mDevice->UnregisterCallBack(this, OcDeviceEvent::ConnectEvent);
        mDevice->UnregisterCallBack(this, OcDeviceEvent::StreamEvent);
    }
}

BEGIN_MESSAGE_MAP(GenICamMenuDlg, GenICamDlg)
    ON_MESSAGE(WM_ACQUISITIONSTART, &GenICamMenuDlg::OnAcquisitionstart)
    ON_MESSAGE(WM_ACQUISITIONSTOP, &GenICamMenuDlg::OnAcquisitionstop)
END_MESSAGE_MAP()


// GenICamMenuDlg 消息处理程序


BOOL GenICamMenuDlg::OnInitDialog()
{
    GenICamDlg::OnInitDialog();

    // TODO:  在此添加额外的初始化

    if (mDevice)
    {
        CreateMenuMap(mDevice->GetNodeMap()->GetRootNode());
    }

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}

void GenICamMenuDlg::OnDeviceEvent(OcDevice * Device, OcDeviceEvent * Event)
{
    OcDeviceEvent::EventType Type = Event->GetEventType();

    if (OcDeviceEvent::ConnectEvent == Type)
    {
        OcDeviceConnectEvent* ConnectEvent = dynamic_cast<OcDeviceConnectEvent*>(Event);
        if (!StreamEvent)
            return;

        if (!IsWindow(GetSafeHwnd()))
            return;

        if (OcDeviceConnectEvent::ConnectedEvent == ConnectEvent->GetConnectEventType())
        {
            SetConnectLostFlg(false);
            PostMessage(WM_USERREFRESHSTATE);
        }
        else if (OcDeviceConnectEvent::ConnectLostEvent == ConnectEvent->GetConnectEventType())
        {
            SetConnectLostFlg(true);
        }
    }
    else if (OcDeviceEvent::StreamEvent == Type)
    {
        OcDeviceStreamEvent* StreamEvent = dynamic_cast<OcDeviceStreamEvent*>(Event);
        if (!StreamEvent)
            return;

        if (!IsWindow(GetSafeHwnd()))
            return;

        if (OcDeviceStreamEvent::StreamOpenEvent == StreamEvent->GetStreamEventType())
        {
            PostMessage(WM_USERREFRESHSTATE);
        }
        else if (OcDeviceStreamEvent::StreamCloseEvent == StreamEvent->GetStreamEventType())
        {
            PostMessage(WM_USERREFRESHSTATE);
        }
    }
}

afx_msg LRESULT GenICamMenuDlg::OnAcquisitionstart(WPARAM wParam, LPARAM lParam)
{
    std::vector<DeviceDisplayDlg::WindowParam> *WindowList =
        &mOCTDlg->mDeviceDisDlg.mWindowList;

    for (size_t i = 0; i < WindowList->size(); i++)
    {
        if (this == (*WindowList)[i].GenICamMenu)
        {
            if (!mOCTDlg->mDeviceDisDlg.IsStreaming(i))
                mOCTDlg->mDeviceDisDlg.StartVideoStream( i);
            return 0;
        }
    }

    return 0;
}


afx_msg LRESULT GenICamMenuDlg::OnAcquisitionstop(WPARAM wParam, LPARAM lParam)
{
    std::vector<DeviceDisplayDlg::WindowParam> *WindowList =
        &mOCTDlg->mDeviceDisDlg.mWindowList;

    for (size_t i = 0; i < WindowList->size(); i++)
    {
        if (this == (*WindowList)[i].GenICamMenu)
        {
            if (mOCTDlg->mDeviceDisDlg.IsStreaming(i))
                mOCTDlg->mDeviceDisDlg.StopVideoStream(i);
            return 0;
        }
    }

    return 0;
}

