// DeviceSelectDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceSelectDlg.h"
#include "afxdialogex.h"
#include "OCTDlg.h"


// DeviceSelectDlg 对话框

IMPLEMENT_DYNAMIC(DeviceSelectDlg, CDialog)

DeviceSelectDlg::DeviceSelectDlg(CWnd* pParent /*=NULL*/, FilterType Type)
    : CDialog(IDD_DIALOG_DEVICE_SELECT, pParent)
    , AttentionBox(this)
{
    mParent = pParent;
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mType = (FilterType)(Type&Mask);
    memset(&mSelectWindow, 0, sizeof(mSelectWindow));
}

DeviceSelectDlg::~DeviceSelectDlg()
{
    if (mSelectWindow.Device)
        mSelectWindow.Device->UnregisterCallBack(this, OcDeviceEvent::ConnectEvent);
}

DeviceSelectDlg * DeviceSelectDlg::CreateDeviceSelDlg(CWnd * pParent, FilterType Type)
{
    DeviceSelectDlg *Dlg = new DeviceSelectDlg(pParent, Type);

    INT_PTR nResponse = Dlg->DoModal();
    if (nResponse != IDOK)
    {
        SAFE_DELETE(Dlg);
        return NULL;
    }

    if (!Dlg->mSelectWindow.Device || !Dlg->mSelectWindow.Device->IsConnecting())
    {
        Dlg->CreateAttentionBox(_T("Can not connect to the device."));
        SAFE_DELETE(Dlg);
        return NULL;
    }

    return Dlg;
}

void DeviceSelectDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_COMBO_DEVICE_SELECT, mEditDeviceList);
    CDialog::DoDataExchange(pDX);
}

CString DeviceSelectDlg::GetTitle()
{
    CString Title;
    Title.Format(_T("--[Window:%d]["), mSelectWindow.WindowID);
    Title += *mSelectWindow.Name;
    Title += "]";
    return Title;
}

void DeviceSelectDlg::OnDeviceEvent(OcDevice * Device, OcDeviceEvent *Event)
{
    if (OcDeviceEvent::ConnectEvent == Event->GetEventType())
    {
        OcDeviceConnectEvent* CntEvent = dynamic_cast<OcDeviceConnectEvent*>(Event);
        if (OcDeviceConnectEvent::DisConnectEvent == CntEvent->GetConnectEventType())
        {
            if (mParent)
                mParent->SendMessage(WM_DEVICEDISCONNECT, (WPARAM)Device, (LPARAM)CntEvent);

            mSelectWindow.Device->UnregisterCallBack(this, OcDeviceEvent::ConnectEvent);
            mSelectWindow.Device = NULL;
        }
    }
}

BEGIN_MESSAGE_MAP(DeviceSelectDlg, CDialog)
END_MESSAGE_MAP()


// DeviceSelectDlg 消息处理程序


BOOL DeviceSelectDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    COCTDlg* MainDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    mDeviceDisplayDlg = &MainDlg->mDeviceDisDlg;

    mEditDeviceList.ResetContent();

    int Index = 0;
    for (size_t i = 0; i < mDeviceDisplayDlg->mWindowList.size(); i++)
    {
        if (!mDeviceDisplayDlg->IsConnecting(i))
            continue;

        if (mDeviceDisplayDlg->IsStreaming(i))
        {
            if (!(mType&Streaming))
                continue;
        }
        else
        {
            if (!(mType&NoStream))
                continue;
        }

        CString ItemName;
        ItemName.Format(_T("Window%d:"), i);
        ItemName += *mDeviceDisplayDlg->mWindowList[i].Name;
        mEditDeviceList.InsertString(Index, ItemName);
        mEditDeviceList.SetItemData(Index, i);
        Index++;
    }

    if (mEditDeviceList.GetCount() <= 0)
    {
        mEditDeviceList.SetCurSel(-1);
        __super::OnCancel();
    }
    else if (mEditDeviceList.GetCount() <= 1)
    {
        mEditDeviceList.SetCurSel(0);
        OnOK();
    }
    else
    {
        mEditDeviceList.SetCurSel(0);
    }

    CRect DlgRect;
    CWnd *Parent = GetParent();
    if (!Parent)
        GetDesktopWindow()->GetWindowRect(DlgRect);
    else
        Parent->GetWindowRect(DlgRect);

    CPoint ParentCenter = DlgRect.CenterPoint();

    GetWindowRect(DlgRect);
    DlgRect.OffsetRect(ParentCenter - DlgRect.CenterPoint());
    MoveWindow(DlgRect);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void DeviceSelectDlg::OnOK()
{
    // TODO: 在此添加专用代码和/或调用基类
    int WindowID = (int)mEditDeviceList.GetItemData(mEditDeviceList.GetCurSel());
    mSelectWindow = mDeviceDisplayDlg->mWindowList[WindowID];

    if (mSelectWindow.Device)
        mSelectWindow.Device->RegisterCallBack(this, OcDeviceEvent::ConnectEvent);
    else
    {
        CreateAttentionBox(_T("Invalid device"));
        __super::OnCancel();
        return;
    }

    __super::OnOK();
}
