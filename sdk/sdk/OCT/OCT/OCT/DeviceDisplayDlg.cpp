// DeviceDisplayDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceDisplayDlg.h"
#include "afxdialogex.h"
#include "OCTDlg.h"
#include "OcGigeDevice.h"
#include "OcU3VDevice.h"

// DeviceDisplayDlg 对话框

IMPLEMENT_DYNAMIC(DeviceDisplayDlg, CDialog)

DeviceDisplayDlg::DeviceDisplayDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_DISPLAY, pParent)
    , AttentionBox(this)
{
    OnInitFinish = false;
    mItemSpacing = 5;
    std::vector<WindowParam>().swap(mWindowList);
    WindowParam Param = { 0 };
    mWindowList.push_back(Param);
    mCurSelWindow = Param;
    mFrameRate = 30.0;
    mAutoConnectEnable = false;
    mLButtonDown = false;
}

DeviceDisplayDlg::~DeviceDisplayDlg()
{
    mMainDlg->SetControlDlg(NULL);
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        DisConnect(i);
    }
    std::vector<WindowParam>().swap(mWindowList);
    SAFE_DELETE(mRBMenuCtrl);
}

void DeviceDisplayDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DeviceDisplayDlg, CDialog)
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_RBUTTONDOWN()
    ON_COMMAND_RANGE(ID_RBMENU_USERITEM, ID_RBMENU_USERITEM + MAX_RBMENU_ITEMCNT, OnRBMenuDone)
    ON_MESSAGE(WM_DEVICEPICTUREREFRESH, &DeviceDisplayDlg::OnDevicePictureRefresh)
    ON_WM_LBUTTONDOWN()
    ON_MESSAGE(WM_DEVICECONNECTLOST, &DeviceDisplayDlg::OnDeviceConnectLost)
    ON_MESSAGE(WM_DEVICESTREAMLOST, &DeviceDisplayDlg::OnDeviceStreamLost)
    ON_MESSAGE(WM_DEVICEDISCOVERY, &DeviceDisplayDlg::OnDeviceDiscovery)
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(WM_CAPTURESTOP, &DeviceDisplayDlg::OnCapturestop)
    ON_MESSAGE(WM_CAPTUREERROR, &DeviceDisplayDlg::OnCaptureerror)
    ON_MESSAGE(WM_REFRESHDISPLAYAREA, &DeviceDisplayDlg::OnRefreshdisplayarea)
    ON_MESSAGE(WM_ACQUISITIONSTOP, &DeviceDisplayDlg::OnAcquisitionstop)
END_MESSAGE_MAP()


// DeviceDisplayDlg 消息处理程序


void DeviceDisplayDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()
   
    DrawBackGround();
    DrawPicture();
}


BOOL DeviceDisplayDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化

    ModifyStyle(0, WS_CLIPCHILDREN);

    mMainDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    mDeviceListDlg = &mMainDlg->mDeviceListDlg;

    mRBMenuCtrl = new RightButtonMenuCtrl(this, RightButtonMenuCtrl::DisplayWindowMenu);

    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        mWindowList[i].PicItem = GetDlgItem(IDC_STATIC_DISPLAY_W1+(int)i);
        mWindowList[i].PicItem->ShowWindow(TRUE);
    }

    for (size_t i = mWindowList.size(); i < MAX_WINDOW_NUM; i++)
    {
        GetDlgItem(IDC_STATIC_DISPLAY_W1 + (int)i)->ShowWindow(FALSE);
    }

    OnInitFinish = true;

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void DeviceDisplayDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialog::OnSize(nType, cx, cy);

    // TODO: 在此处添加消息处理程序代码
    if (nType == SIZE_RESTORED || nType == SIZE_MAXIMIZED)//窗体大小发生变动。处理函数resize
    {
        if (!OnInitFinish)
            return;

        CalcDisplayRect();
        for (size_t i = 0; i < mWindowList.size(); i++)
        {
            if (mWindowList[i].DisCtrl)
                mWindowList[i].DisCtrl->CalcDisplayRect();
        }
        //DrawBackGround();
        //DrawPicture();
        //UpdateWindow();
        //Invalidate();
    }

}

BOOL DeviceDisplayDlg::OnEraseBkgnd(CDC* pDC)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    return TRUE;
    //return CDialog::OnEraseBkgnd(pDC);
}

void DeviceDisplayDlg::OnRButtonDown(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        CRect ItemRect;
        mWindowList[i].PicItem->GetWindowRect(ItemRect);
        ScreenToClient(ItemRect);
        if (ItemRect.PtInRect(point))
        {
            if (mWindowList[i].Device)
            {
                SetSelWindow(mWindowList[i]);
            }
            CPoint pt = point;
            ClientToScreen(&pt);
            mRBMenuCtrl->CreateMenu(pt, i);
            break;
        }
    }

    CDialog::OnRButtonDown(nFlags, point);
}

void DeviceDisplayDlg::OnRBMenuDone(UINT uID)
{
    // TODO: 在此添加命令处理程序代码
    mRBMenuCtrl->OnCommand(uID);
}

afx_msg LRESULT DeviceDisplayDlg::OnDevicePictureRefresh(WPARAM wParam, LPARAM lParam)
{
    ((DlgPicDisplayCtrl*)wParam)->DrawPicture();
    return 0;
}

void DeviceDisplayDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        if (!mWindowList[i].Device)
            continue;
        CRect ItemRect;
        mWindowList[i].PicItem->GetWindowRect(ItemRect);
        ScreenToClient(ItemRect);
        if (ItemRect.PtInRect(point))
        {
            SetSelWindow(mWindowList[i]);
            break;
        }
    }

    if (mCurSelWindow.DisCtrl)
    {
        CRect ItemRect;
        mCurSelWindow.PicItem->GetWindowRect(ItemRect);
        ScreenToClient(ItemRect);
        if (ItemRect.PtInRect(point))
        {
            mMousePt = point;
            mLButtonDown = true;
            mCurSelWindow.DisCtrl->MouseLButtonDown();
            SetCapture();
        }
    }

    CDialog::OnLButtonDown(nFlags, point);
}

void DeviceDisplayDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    if (mLButtonDown)
    {
        ReleaseCapture();
        mLButtonDown = false;
    }

    __super::OnLButtonUp(nFlags, point);
}


void DeviceDisplayDlg::OnMouseMove(UINT nFlags, CPoint point)
{
    //TODO: 在此添加消息处理程序代码和/或调用默认值
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        if (!mWindowList[i].DisCtrl)
            continue;

        if (mWindowList[i].DisCtrl->IsSuitableZoom())
            continue;

        CRect ItemRect;
        mWindowList[i].PicItem->GetWindowRect(ItemRect);
        ScreenToClient(ItemRect);
        if (ItemRect.PtInRect(point))
        {
            HCURSOR hCur = LoadCursor(NULL, IDC_SIZEALL);
            ::SetCursor(hCur);
            break;
        }
    }

    if (mLButtonDown && mCurSelWindow.DisCtrl)
    {
        mCurSelWindow.DisCtrl->MoveROI(mMousePt - point);
        mMousePt = point;
    }

    __super::OnMouseMove(nFlags, point);
}

bool DeviceDisplayDlg::SetWindowCount(size_t Count)
{
    if (Count > MAX_WINDOW_NUM || Count == 3 || Count == 0)
        return false;

    size_t CurCount = mWindowList.size();

    if (CurCount == Count)
        return true;

    if (CurCount < Count)
    {
        for (size_t i = CurCount; i < Count; i++)
        {
            WindowParam Param = { 0 };
            mWindowList.push_back(Param);
        }
    }
    else
    {
        for (auto it = mWindowList.begin()+Count; it != mWindowList.end();)
        {
            if ((*it).Device)
                DisConnect(GetWindowIDFromInfo((*it).Device->GetDeviceInfo()));
            it = mWindowList.erase(it);
        }
    }

    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        mWindowList[i].PicItem = GetDlgItem(IDC_STATIC_DISPLAY_W1 + (int)i);
        mWindowList[i].PicItem->ShowWindow(TRUE);
    }

    for (size_t i = mWindowList.size(); i < MAX_WINDOW_NUM; i++)
    {
        GetDlgItem(IDC_STATIC_DISPLAY_W1 + (int)i)->ShowWindow(FALSE);
    }

    PostMessage(WM_SIZE);
    return true;
}

size_t DeviceDisplayDlg::GetWindowCount()
{
    return mWindowList.size();
}

bool DeviceDisplayDlg::SetFrameRate(double fps)
{
    for (auto it = mWindowList.begin(); it != mWindowList.end(); it++)
    {
        DlgPicDisplayCtrl* DisCtrl = (*it).DisCtrl;

        if (!DisCtrl)
            continue;

        if (!DisCtrl->SetFrameRate(fps))
            return false;
    }

    mFrameRate = fps;

    return true;
}

double DeviceDisplayDlg::GetFrameRate()
{
    return mFrameRate;
}

void DeviceDisplayDlg::DrawBackGround()
{
    CRect DlgRect;
    GetClientRect(DlgRect);

    CDC* dc = GetDC();

    CBrush Brush(RGB(255, 255, 255));
    dc->SelectObject(Brush);
    CPen Pen(PS_SOLID, 1, RGB(255, 255, 255));
    dc->SelectObject(Pen);
    dc->Rectangle(DlgRect);
    Pen.DeleteObject();
    Brush.DeleteObject();

    ReleaseDC(dc);
}

void DeviceDisplayDlg::DrawPicture()
{
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        CDC *dc = mWindowList[i].PicItem->GetDC();
        CDC TempDC;
        CBitmap TempMap;

        CRect ItemRect;
        mWindowList[i].PicItem->GetClientRect(ItemRect);

        TempDC.CreateCompatibleDC(dc);
        TempMap.CreateCompatibleBitmap(dc, ItemRect.Width(), ItemRect.Height());
        TempDC.SelectObject(TempMap);

        CBrush Brush;
        //if (!RefreshBakGround && mWindowList[i].Status == Streaming)
        //{
        //    Brush.CreateStockObject(NULL_BRUSH);
        //    dc->SelectObject(Brush);
        //}
        if (Free == mWindowList[i].Status)
            Brush.CreateSolidBrush(RGB(192, 192, 192));
        else if (ConnectLost == mWindowList[i].Status || StreamLost == mWindowList[i].Status)
            Brush.CreateSolidBrush(RGB(230, 230, 192));
        else
            Brush.CreateSolidBrush(RGB(255, 255, 255));
        TempDC.SelectObject(Brush);

        CPen Pen;
        if (!mWindowList[i].Device || !mCurSelWindow.Device)
            Pen.CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        else if (*mCurSelWindow.Device->GetDeviceInfo() == *mWindowList[i].Device->GetDeviceInfo())
            Pen.CreatePen(PS_SOLID, 3, RGB(0, 120, 215));
        else
            Pen.CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        TempDC.SelectObject(Pen);
        TempDC.Rectangle(ItemRect);

        if (mWindowList[i].DisCtrl)
            mWindowList[i].DisCtrl->DrawPicture(&TempDC);

        Pen.DeleteObject();
        Brush.DeleteObject();
        dc->BitBlt(0, 0, ItemRect.Width(), ItemRect.Height(), &TempDC, 0, 0, SRCCOPY);
        TempMap.DeleteObject();
        TempDC.DeleteDC();

        mWindowList[i].PicItem->ReleaseDC(dc);
    }
}

void DeviceDisplayDlg::CalcDisplayRect()
{
    CRect DlgRect;
    GetClientRect(DlgRect);

    size_t WindowNum = mWindowList.size();

    if (1 == WindowNum)
    {
        CRect ItemRect = DlgRect;
        ItemRect.InflateRect(-mItemSpacing, -mItemSpacing, -mItemSpacing, -mItemSpacing);
        mWindowList[0].PicItem->MoveWindow(ItemRect);
    }
    else if (2 == WindowNum)
    {
        CRect ItemRect = DlgRect;
        LONG HalfWidth = DlgRect.Width() / 2;
        ItemRect.InflateRect(-mItemSpacing, -mItemSpacing, -HalfWidth-mItemSpacing, -mItemSpacing);
        mWindowList[0].PicItem->MoveWindow(ItemRect);
        ItemRect = DlgRect;
        ItemRect.InflateRect(-HalfWidth-mItemSpacing, -mItemSpacing, -mItemSpacing, -mItemSpacing);
        mWindowList[1].PicItem->MoveWindow(ItemRect);
    }
    else if (4 == WindowNum)
    {
        CRect ItemRect = DlgRect;
        LONG HalfWidth = DlgRect.Width() / 2;
        LONG HalfHeight = DlgRect.Height() / 2;
        ItemRect.InflateRect(-mItemSpacing, -mItemSpacing, -HalfWidth-mItemSpacing, -HalfHeight-mItemSpacing);
        mWindowList[0].PicItem->MoveWindow(ItemRect);
        ItemRect = DlgRect;
        ItemRect.InflateRect(-HalfWidth-mItemSpacing, -mItemSpacing, -mItemSpacing, -HalfHeight-mItemSpacing);
        mWindowList[1].PicItem->MoveWindow(ItemRect);
        ItemRect = DlgRect;
        ItemRect.InflateRect(-mItemSpacing, -HalfHeight-mItemSpacing, -HalfWidth-mItemSpacing, -mItemSpacing);
        mWindowList[2].PicItem->MoveWindow(ItemRect);
        ItemRect = DlgRect;
        ItemRect.InflateRect(-HalfWidth-mItemSpacing, -HalfHeight-mItemSpacing, -mItemSpacing, -mItemSpacing);
        mWindowList[3].PicItem->MoveWindow(ItemRect);
    }
}

bool DeviceDisplayDlg::CreateAndConnectDevice(size_t Index, OcDeviceInfo * Info, CString Name)
{
    if (!IsWindow(this->m_hWnd))
        return false;
        
    if (Index >= mWindowList.size())
        return false;

    WindowParam* Param = &mWindowList[Index];

    if (Param->Device)
        return false;

    if (Connecting == Param->Status || Streaming == Param->Status)
        return false;

    OcResult Result;
    if (Info->IsCaptureCardDevice())
        Result = mMainDlg->mCardDlg->CreateDevice(Info, Param->Device);
    else
        Param->Device = OcDevice::CreateDevice(Info, &Result);
    
    if (!Param->Device)
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Create Device Error"));
        return false;
    }

    Result = DeviceRefreshParam(Param->Device);
    if (Result.IsFail())
    {
        SAFE_DELETE(Param->Device);
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Open Device Error"));
        return false;
    }

    Result = Param->Device->Connect();
    if (Result.IsFail())
    {
        SAFE_DELETE(Param->Device);
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Open Device Error"));
        return false;
    }

    if (OcDeviceInfo::U3VDevice == Param->Device->GetDeviceType())
    {
        OcU3VDevice * U3vDevice = dynamic_cast<OcU3VDevice*>(Param->Device);
        OcGenINode* LockNode = U3vDevice->GetNodeMap()->GetNode("TLParamsLocked");
        //if (!LockNode)
        //{
        //    SAFE_DELETE(Param->Device);
        //    CreateAttentionBox(_T("Have no TLParamsLocked feature."), _T("Open Device Error"));
        //    return false;
        //}

        if (LockNode && LockNode->ToString() != "0")
        {
            U3vDevice->CreateAndOpenStream();
            U3vDevice->CloseAndFreeStream();
        }
    }

    Result = RefreshGigeStreamParam(dynamic_cast<OcGigeDevice*>(Param->Device));
    if (Result.IsFail())
    {
        SAFE_DELETE(Param->Device);
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Open Device Error"));
        return false;
    }

    Param->Device->RegisterCallBack(this, OcDeviceEvent::StreamEvent);
    Param->Device->RegisterCallBack(this, OcDeviceEvent::ConnectEvent);

    Param->Name = new CString(Name);
    Param->WindowID = Index;
    Param->Status = Connecting;

    Param->GenICamMenu = new GenICamMenuDlg(mMainDlg, Param->Device);
    Param->GenICamMenu->Create(IDD_DIALOG_GENICAM_MENU, mMainDlg);
    mMainDlg->SetControlDlg(Param->GenICamMenu);

    Param->DeviceStatus = new DeviceStatusDlg(mMainDlg, Param->Device);
    Param->DeviceStatus->Create(IDD_DIALOG_STATUS, mMainDlg);
    mMainDlg->SetStatusDlg(Param->DeviceStatus);

    Param->DisCtrl = new DlgPicDisplayCtrl(this, Param->Device, (CStatic*)Param->PicItem);
    Param->DisCtrl->mDeviceStatusDlg = Param->DeviceStatus;
    Param->DisCtrl->SetFrameRate(mFrameRate);
    Param->DisCtrl->SetIniParam(&mIniSetting);

    SetSelWindow(*Param);
    
    mDeviceListDlg->PostMessage(WM_DEVICELISTREFRESH);

    Invalidate();
    return true;
}

bool DeviceDisplayDlg::DisConnect(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    //if (ConnectLost == mWindowList[nID].Status || StreamLost == mWindowList[nID].Status)
    //{
    //    mWindowList[nID].Status = Free;
    //    if (IsWindow(this->m_hWnd))
    //        Invalidate();
    //    return true;
    //}

    if (!mWindowList[nID].Device)
        return false;

    //mMainDlg->SetControlDlg(NULL);

    if (nID == GetWindowIDFromInfo(mCurSelWindow.Device->GetDeviceInfo()))
    {
        WindowParam Param = { 0 };
        for (size_t i = 0; i < mWindowList.size(); i++)
        {
            if (nID == i)
                continue;
            if (mWindowList[i].Device)
            {
                Param = mWindowList[i];
                break;
            }
        }
        SetSelWindow(Param);
    }

    StopVideoStream(nID);

    mWindowList[nID].Device->UnregisterCallBack(this, OcDeviceEvent::StreamEvent);
    mWindowList[nID].Device->UnregisterCallBack(this, OcDeviceEvent::ConnectEvent);

    SAFE_DELETE(mWindowList[nID].DisCtrl);
    mWindowList[nID].GenICamMenu->DestroyWindow();
    SAFE_DELETE(mWindowList[nID].GenICamMenu);
    mWindowList[nID].DeviceStatus->DestroyWindow();
    SAFE_DELETE(mWindowList[nID].DeviceStatus);
    SAFE_DELETE(mWindowList[nID].Name);
    SAFE_DELETE(mWindowList[nID].Device);

    mWindowList[nID].Status = Free;

    mDeviceListDlg->PostMessage(WM_DEVICELISTREFRESH);

    if (IsWindow(this->m_hWnd))
        Invalidate();
    return true;
}

size_t DeviceDisplayDlg::GetWindowIDFromInfo(OcDeviceInfo * Info)
{
    if (!Info)
        return -1;

    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        if (!mWindowList[i].Device)
            continue;

        if (*mWindowList[i].Device->GetDeviceInfo() == *Info)
            return i;
    }

    return -1;
}

void DeviceDisplayDlg::CloseAllDevice()
{
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        DisConnect(i);
    }
}

bool DeviceDisplayDlg::StartVideoStream(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    if (!mWindowList[nID].Device || !mWindowList[nID].DisCtrl)
        return false;

    if (mWindowList[nID].DisCtrl->Start())
    {
        mWindowList[nID].Status = Streaming;
        return true;
    }
    else
        return false;
}

bool DeviceDisplayDlg::StopVideoStream(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    if (!mWindowList[nID].Device || !mWindowList[nID].DisCtrl)
        return false;

    if (mWindowList[nID].DisCtrl->Stop())
    {
        mWindowList[nID].Status = Connecting;
        return true;
    }
    else
        return false;
}

bool DeviceDisplayDlg::IsFree(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    return Free == mWindowList[nID].Status;
}

bool DeviceDisplayDlg::IsConnecting(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    if (!mWindowList[nID].Device)
        return false;

    return mWindowList[nID].Device->IsConnecting();
}

bool DeviceDisplayDlg::IsStreaming(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    if (!mWindowList[nID].Device || !mWindowList[nID].DisCtrl)
        return false;

    return mWindowList[nID].DisCtrl->IsStreaming();
}

bool DeviceDisplayDlg::SetSelWindow(size_t nID)
{
    if (nID >= mWindowList.size())
        return false;

    if (!mWindowList[nID].Device)
        return false;

    if (mCurSelWindow.Device == mWindowList[nID].Device)
        return true;

    mMainDlg->SetControlDlg(mWindowList[nID].GenICamMenu);
    mMainDlg->SetStatusDlg(mWindowList[nID].DeviceStatus);
    mCurSelWindow = mWindowList[nID];
    if (IsWindow(this->m_hWnd))
        Invalidate();
    return true;
}

bool DeviceDisplayDlg::SetSelWindow(OcDeviceInfo* Info)
{
    return SetSelWindow(GetWindowIDFromInfo(Info));
}

bool DeviceDisplayDlg::SetAutoConnectEnable(bool Enable)
{
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        if (!mWindowList[i].Device)
            continue;

        mWindowList[i].Device->SetDeviceAutoRecovery(Enable);
    }

    mAutoConnectEnable = Enable;
    return true;
}

bool DeviceDisplayDlg::IsAutoConnect()
{
    return mAutoConnectEnable;
}

void DeviceDisplayDlg::SetSelWindow(WindowParam &Window)
{
    if (mCurSelWindow.Device == Window.Device)
        return;

    mMainDlg->SetControlDlg(Window.GenICamMenu);
    mMainDlg->SetStatusDlg(Window.DeviceStatus);
    mCurSelWindow = Window;
    if (Window.Device)
        mDeviceListDlg->SetSelTreeItem(Window.Device->GetDeviceInfo());
    else
        mDeviceListDlg->SetSelTreeItem(NULL);

    if (IsWindow(this->m_hWnd))
        Invalidate();
}

void DeviceDisplayDlg::OnDeviceEvent(OcDevice * Device, OcDeviceEvent * Event)
{
    if (OcDeviceEvent::ConnectEvent == Event->GetEventType())
    {
        OcDeviceConnectEvent* CntEvent = dynamic_cast<OcDeviceConnectEvent*>(Event);
        if (OcDeviceConnectEvent::ConnectLostEvent == CntEvent->GetConnectEventType())
        {
            if (IsWindow(this->m_hWnd))
                PostMessage(WM_DEVICECONNECTLOST, (WPARAM)Device, NULL);
        }
        else if (OcDeviceConnectEvent::ConnectedEvent == CntEvent->GetConnectEventType())
        {
            for (size_t i = 0; i < mWindowList.size(); i++)
            {
                if (Device == mWindowList[i].Device)
                {
                    if (ConnectLost == mWindowList[i].Status)
                        mWindowList[i].Status = Connecting;
                    else if (StreamLost == mWindowList[i].Status)
                        mWindowList[i].Status = Streaming;
                }
            }

            if (IsWindow(this->m_hWnd))
                Invalidate();
        }
    }
    else if (OcDeviceEvent::StreamEvent == Event->GetEventType())
    {
        OcDeviceStreamEvent * StreamEvent = dynamic_cast<OcDeviceStreamEvent*>(Event);
        if (OcDeviceStreamEvent::AcquisitionStop == StreamEvent->GetStreamEventType())
        {
            for (size_t i = 0; i < mWindowList.size(); i++)
            {
                if (Device == mWindowList[i].Device)
                {
                    PostMessage(WM_ACQUISITIONSTOP, i);
                    break;
                }
            }
        }
    }
}

OcResult DeviceDisplayDlg::DeviceRefreshParam(OcDevice * Device)
{
    MenuSettingCommDlg::CommParam *Param = &mIniSetting.mCommunication.mCommParam;

    OcResult Result = Device->SetHeartbeatEnable(Param->HeartbeatEnable);
    if (Result.IsFail())
        return Result;

    Result = Device->SetHeartbeatTime(Param->HeartbeatTimeOut);
    if (Result.IsFail())
        return Result;

    Result = Device->SetCommandRetryCount(Param->CmdRetryCnt);
    if (Result.IsFail())
        return Result;

    Result = Device->SetDeviceAutoRecovery(IsAutoConnect());
    if (Result.IsFail())
        return Result;
    
    return OcResult::OK;
}

bool DeviceDisplayDlg::MouseWheel(MSG * pMsg)
{
    if (mLButtonDown)
        return false;
    
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        if (!mWindowList[i].DisCtrl)
            continue;

        CRect Rect;
        mWindowList[i].PicItem->GetWindowRect(Rect);
        if (Rect.PtInRect(pMsg->pt))
        {
            mWindowList[i].DisCtrl->MouseWheel(pMsg->pt, GET_WHEEL_DELTA_WPARAM(pMsg->wParam));
            return true;
        }

    }
    
    return false;
}

OcResult DeviceDisplayDlg::RefreshGigeStreamParam(OcGigeDevice * Device)
{
    if (!Device)
        return OcResult::OK;

    OcResult Result;

    if (mIniSetting.mGigeStream.mStreamParam.StreamPacketSetEnable)
    {
        Result = Device->NegotiatePacketSize(mIniSetting.mGigeStream.mStreamParam.StreamPacketSize);
        if (Result.IsFail())
        {
            OcString ErrorMsg = Result.GetDetailDescription();
            OcGenINodeMap* INodeMap = Device->GetNodeMap();
            if (!INodeMap)
                return OcResult(Result.GetErrorCode(), ErrorMsg + " And have no \"DeviceStreamChannelPacketSize\" Or \"GevSCPSPacketSize\" feature.");

            OcGenIInteger * PacketSizeNode = INodeMap->GetIntegerReg("DeviceStreamChannelPacketSize");
            if (!PacketSizeNode)
            {
                PacketSizeNode = INodeMap->GetIntegerReg("GevSCPSPacketSize");
                if (!PacketSizeNode)
                    return OcResult(Result.GetErrorCode(), ErrorMsg + " And have no \"DeviceStreamChannelPacketSize\" Or \"GevSCPSPacketSize\" feature.");
            }

            int64_t PacketSize;
            Result = PacketSizeNode->GetValue(PacketSize);
            if (Result.IsFail())
                return OcResult(Result.GetErrorCode(), ErrorMsg + " And get GevPacketSize error.");

            OcString Temp;
            Temp.Format(" Recommended PacketSize is %d, and use it.", PacketSize);
            CreateAttentionBox((ErrorMsg + Temp).GetWchar(), _T("Set Packet Size Warning"), MB_OK | MB_ICONWARNING);
        }
    }


    return OcResult::OK;
}

afx_msg LRESULT DeviceDisplayDlg::OnDeviceConnectLost(WPARAM wParam, LPARAM lParam)
{
    for (size_t i = 0; i < mWindowList.size(); i++)
    {
        if ((OcDevice*)wParam == mWindowList[i].Device)
        {
            if (IsAutoConnect())
            {
                mWindowList[i].Status = ConnectLost;
                if (mWindowList[i].Device->IsStreamOpen())
                    mWindowList[i].Status = StreamLost;
            }
            else
            {
                mMainDlg->CreateAttentionBox((*mWindowList[i].Name) + _T(" Lost!"), _T("Device Lost"), MB_OK | MB_ICONWARNING, false);
                DisConnect(mWindowList[i].WindowID);
            }

            if (IsWindow(this->m_hWnd))
                Invalidate();

            break;
        }
    }

    return 0;
}


afx_msg LRESULT DeviceDisplayDlg::OnDeviceStreamLost(WPARAM wParam, LPARAM lParam)
{
    //for (size_t i = 0; i < mWindowList.size(); i++)
    //{
    //    if ((OcDevice*)wParam == mWindowList[i].Device)
    //    {
    //        OcDeviceInfo* Info = mWindowList[i].BakDeviceInfo;
    //        if (IsAutoConnect())
    //        {
    //            mWindowList[i].BakDeviceInfo = NULL;
    //        }
    //        DisConnect(mWindowList[i].WindowID);
    //        if (IsAutoConnect())
    //        {
    //            mWindowList[i].BakDeviceInfo = Info;
    //            mWindowList[i].Status = StreamLost;
    //        }
    //        break;
    //    }
    //}

    return 0;
}


afx_msg LRESULT DeviceDisplayDlg::OnDeviceDiscovery(WPARAM wParam, LPARAM lParam)
{
    //std::vector<DeviceListDlg::DeviceStatus>DeviceList;

    //mDeviceListDlg->CloneDeviceList(DeviceList);

    //for (size_t i = 0; i < DeviceList.size(); i++)
    //{
    //    DeviceListDlg::DeviceStatus* List = &DeviceList[i];

    //    for (size_t j = 0; j < mWindowList.size(); j++)
    //    {
    //        if (!mWindowList[j].BakDeviceInfo)
    //            continue;

    //        if (*List->Info != *mWindowList[j].BakDeviceInfo)
    //            continue;

    //        if (mWindowList[j].Status == ConnectLost)
    //        {
    //            CreateAndConnectDevice(j, List->Info, List->ItemName);
    //            PostMessage(WM_SIZE);
    //        }
    //        else if (mWindowList[j].Status == StreamLost)
    //        {
    //            if (CreateAndConnectDevice(j, List->Info, List->ItemName))
    //                StartVideoStream(j);
    //            PostMessage(WM_SIZE);
    //        }
    //        break;
    //    }
    //}

    //mDeviceListDlg->DestroyDeviceList(DeviceList);
    return 0;
}


BOOL DeviceDisplayDlg::PreTranslateMessage(MSG* pMsg)
{
    // TODO: 在此添加专用代码和/或调用基类

    if (WM_MOUSEWHEEL == pMsg->message)
    {
        if (MouseWheel(pMsg))
            return TRUE;
    }

    return __super::PreTranslateMessage(pMsg);
}





afx_msg LRESULT DeviceDisplayDlg::OnCapturestop(WPARAM wParam, LPARAM lParam)
{
    ((DlgPicDisplayCtrl*)wParam)->CaptureStop();
    return 0;
}


afx_msg LRESULT DeviceDisplayDlg::OnCaptureerror(WPARAM wParam, LPARAM lParam)
{
    ((DlgPicDisplayCtrl*)wParam)->CaptureError();
    return 0;
}


afx_msg LRESULT DeviceDisplayDlg::OnRefreshdisplayarea(WPARAM wParam, LPARAM lParam)
{
    ((DlgPicDisplayCtrl*)wParam)->CalcDisplayRect();
    Invalidate();
    return 0;
}


afx_msg LRESULT DeviceDisplayDlg::OnAcquisitionstop(WPARAM wParam, LPARAM lParam)
{
    StopVideoStream(size_t(wParam));
    return 0;
}
