// DeviceStatusDlg.cpp : ʵ���ļ�
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceStatusDlg.h"
#include "afxdialogex.h"
#include "OcU3VDeviceInfo.h"
#include "OcGigeDeviceInfo.h"
#include "OcGigeStream.h"
#include "OCTDlg.h"

StatusItem::StatusItem(StatusParam & Param)
{
    mParam = Param;
}

StatusItem::~StatusItem()
{
}

void StatusItem::Draw(CDC * dc)
{
    if (dc->GetCurrentFont() != mParam.Font)
        dc->SelectObject(mParam.Font);

    dc->Rectangle(mParam.Rect);
    CRect DisRect = mParam.Rect;
    DisRect.left += 20;
    dc->DrawText(mParam.Title, DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);

    DisRect = mParam.Rect;
    DisRect.left += mParam.Rect.Width() / 2;
    dc->Rectangle(DisRect);
    if (mParam.Func && mParam.ParentWnd)
    {
        FunInParam InParam = { 0 };
        InParam.Node = mParam.Node;
        (mParam.ParentWnd->*mParam.Func)(&InParam);
        dc->DrawText(_T(" ") + InParam.Value, DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
    }
}

//////////////////////////////////////////////////////////////////////////



StatusCategory::StatusCategory(CategoryParam & Param)
{
    mParam = Param;
    std::vector<StatusItem*>().swap(StatusItemList);
}

StatusCategory::~StatusCategory()
{
    for (size_t i = 0; i < StatusItemList.size(); i++)
    {
        SAFE_DELETE(StatusItemList[i]);
    }
    std::vector<StatusItem*>().swap(StatusItemList);
}

void StatusCategory::Draw(CDC * dc)
{
    if (dc->GetCurrentFont() != mParam.Font)
        dc->SelectObject(mParam.Font);
    dc->Rectangle(mParam.Rect);
    dc->DrawText(mParam.Title, mParam.Rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
}

void StatusCategory::DrawList(CDC * dc)
{
    for (size_t i = 0; i < StatusItemList.size(); i++)
    {
        StatusItemList[i]->Draw(dc);
    }
}

//////////////////////////////////////////////////////////////////////////



// DeviceStatusDlg �Ի���

IMPLEMENT_DYNAMIC(DeviceStatusDlg, CDialog)

DeviceStatusDlg::DeviceStatusDlg(CWnd* pParent /*= NULL*/, OcDevice* Device)
    : CDialog(IDD_DIALOG_STATUS, pParent)
{
    mDevice = Device;
    OnInitFinish = false;
    mStatusBitMap = NULL;
    std::vector<StatusCategory*>().swap(mCategoryList);
    mStreamInfoValid = false;
    mStreamMsg = _T("");
}

DeviceStatusDlg::~DeviceStatusDlg()
{
    SAFE_DELETE(mStatusBitMap);
    for (size_t i = 0; i < mCategoryList.size(); i++)
    {
        SAFE_DELETE(mCategoryList[i]);
    }
    std::vector<StatusCategory*>().swap(mCategoryList);
}

void DeviceStatusDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_STATIC_DEVICESTATUS, mStatusMap);
    DDX_Control(pDX, IDC_SCROLLBAR_DEVICESTATUS, mStatusScrollBar);
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DeviceStatusDlg, CDialog)
    ON_WM_PAINT()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_VSCROLL()
    ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()


// DeviceStatusDlg ��Ϣ��������


BOOL DeviceStatusDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  �ڴ����Ӷ���ĳ�ʼ��
    ModifyStyle(0, WS_CLIPCHILDREN);

    mBrush.CreateSolidBrush(RGB(255, 255, 255));
    mPen.CreatePen(PS_SOLID, 1, RGB(220, 220, 220));

    COCTDlg *mOCTDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    LOGFONT LogFont;
    mOCTDlg->mBaseFont->GetLogFont(&LogFont);

    mItemFont.CreateFontIndirect(&LogFont);

    LogFont.lfWeight = FW_BOLD;
    mCategoryFont.CreateFontIndirect(&LogFont);

    mItemHeight = mOCTDlg->mBaseFontHeight+4;

    SCROLLINFO si;
    mStatusScrollBar.GetScrollInfo(&si);
    si.nPage = 1;
    mStatusScrollBar.SetScrollInfo(&si);

    RefreshPicRect();
    CreateCategoryList();

    OnInitFinish = true;
    return TRUE;  // return TRUE unless you set the focus to a control
                  // �쳣: OCX ����ҳӦ���� FALSE
}


void DeviceStatusDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: �ڴ˴�������Ϣ�����������
                       // ��Ϊ��ͼ��Ϣ���� CDialog::OnPaint()
    DrawBackGround();
    CreateBitMap();
    ItemBitMapPaint();
    mStatusScrollBar.RedrawWindow();
    RefreshScroll();
}


void DeviceStatusDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialog::OnSize(nType, cx, cy);

    // TODO: �ڴ˴�������Ϣ�����������
    if (nType == SIZE_RESTORED || nType == SIZE_MAXIMIZED)//�����С�����䶯����������resize
    {
        if (!OnInitFinish)
        {
            return;
        }

        RefreshPicRect();
        CreateCategoryList();

        Invalidate(FALSE);
        mStatusScrollBar.Invalidate(FALSE);
    }
}


BOOL DeviceStatusDlg::OnEraseBkgnd(CDC* pDC)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ
    return TRUE;
    //return CDialog::OnEraseBkgnd(pDC);
}

void DeviceStatusDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ
    int iPos = nPos;
    int CurPos = pScrollBar->GetScrollPos();
    int iMin = 0, iMax = 0;
    pScrollBar->GetScrollRange(&iMin, &iMax);

    switch (nSBCode)
    {
    case SB_THUMBTRACK://�϶�����
        iPos = max(iPos, iMin);
        iPos = min(iPos, iMax);
        pScrollBar->SetScrollPos(iPos, FALSE);
        if (mShowStartIndex != iPos)
        {
            mShowStartIndex = iPos;
            ItemBitMapPaint();
        }
        break;

    case SB_LINEUP://����ϱߵļ�ͷ
        if (CurPos > iMin)
        {
            pScrollBar->SetScrollPos(CurPos - 1, TRUE);
            mShowStartIndex = CurPos - 1;
            ItemBitMapPaint();
        }
        break;

    case SB_LINEDOWN://����±ߵļ�ͷ
        if (CurPos < iMax)
        {
            pScrollBar->SetScrollPos(CurPos + 1, TRUE);
            mShowStartIndex = CurPos + 1;
            ItemBitMapPaint();
        }
        break;

    case SB_PAGEUP://����������Ϸ��հ�
        if (CurPos - 3 > iMin)
        {
            pScrollBar->SetScrollPos(CurPos - 3, TRUE);
            mShowStartIndex = CurPos - 3;
            ItemBitMapPaint();
        }
        else
        {
            pScrollBar->SetScrollPos(iMin, TRUE);
            mShowStartIndex = iMin;
            ItemBitMapPaint();
        }
        break;

    case SB_PAGEDOWN://����������·��հ�
        if (CurPos + 3 < iMax)
        {
            pScrollBar->SetScrollPos(CurPos + 3, TRUE);
            mShowStartIndex = CurPos + 3;
            ItemBitMapPaint();
        }
        else
        {
            pScrollBar->SetScrollPos(iMax, TRUE);
            mShowStartIndex = iMax;
            ItemBitMapPaint();
        }
        break;

    default:
        break;
    }
    CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
}

BOOL DeviceStatusDlg::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ
        CRect DlgRect;
        GetClientRect(DlgRect);
        ClientToScreen(DlgRect);
        if (DlgRect.PtInRect(pt))
        {
            int Pos, CurPos = mStatusScrollBar.GetScrollPos();
            int iMin = 0, iMax = 0;
            mStatusScrollBar.GetScrollRange(&iMin, &iMax);
    
            Pos = CurPos - zDelta * 3 / 120;
            Pos = max(Pos, iMin);
            Pos = min(Pos, iMax);
            if (Pos != CurPos)
            {
                mStatusScrollBar.SetScrollPos(Pos);
                mShowStartIndex = Pos;
                ItemBitMapPaint();
            }
        }
    return CDialog::OnMouseWheel(nFlags, zDelta, pt);
}

void DeviceStatusDlg::RefreshStreamInfo(OcStreamImage * Image, double OutputFps)
{
    if (!Image)
    {
        mStreamInfoValid = false;
        return;
    }

    mPixelFormat = Image->GetPixelFormat();
    mImageResolution[0] = Image->GetWidth();
    mImageResolution[1] = Image->GetHeight();
    mImageStartPosition[0] = Image->GetStartX();
    mImageStartPosition[1] = Image->GetStartY();
    mOutputFps = OutputFps;

    mStreamInfoValid = true;
}

void DeviceStatusDlg::RefreshStreamMessage(double OutputFps, OcString & ErrorMsg)
{
    OcStream* Stream = mDevice->GetStream();

    mMsgEditLock.lock();
    if (!Stream)
    {
        OutputDebugString(_T("[STATUS] RefreshStreamMessage: Stream is null\n"));
        mMsgEditLock.unlock();
        return;
    }

    CString Str = _T("");
    CString Temp;
    Temp.Format(_T("Stream: %llu frame  "), Stream->GetStreamFrameCounter());
    Str += Temp;

    Temp.Format(_T("%.02f FPS  "), Stream->GetStreamFrameRate());
    Str += Temp;

    Temp.Format(_T("%.02f Mbps  "), Stream->GetStreamBandwidth());
    Str += Temp;

    Temp.Format(_T("Display: %.02f FPS\r\n"), OutputFps);
    Str += Temp;

    Temp.Format(_T("Error count: %llu  "), Stream->GetStreamErrorFrameCounter());
    Str += Temp;

    Temp.Format(_T("Last Error Message: %s\r\n"), Stream->GetStreamLastErrorString().GetWchar());
    Str += Temp;

    Temp.Format(_T("Warning Message: %s\r\n"), Stream->GetStreamWarningString().GetWchar());
    Str += Temp;

    Temp.Format(_T("SDK Message: %s"), ErrorMsg.GetWchar());
    Str += Temp;

    mStreamMsg = Str;

    OutputDebugString(_T("[STATUS] RefreshStreamMessage: updated - ") + Str + _T("\n"));

    mMsgEditLock.unlock();
}

void DeviceStatusDlg::GetStreamMessageString(CString & Msg)
{
    mMsgEditLock.lock();
    Msg = mStreamMsg;
    mMsgEditLock.unlock();
}

void DeviceStatusDlg::SetStreamMessageString(CString & Msg)
{
    mMsgEditLock.lock();
    mStreamMsg = Msg;
    mMsgEditLock.unlock();
}

uint32_t DeviceStatusDlg::GetStreamMsgLineNum()
{
    return uint32_t(4);
}

void DeviceStatusDlg::DrawBackGround()
{
    CDC *dc = GetDC();
    CRect DlgRect;
    GetClientRect(DlgRect);

    CBrush Brush(RGB(255, 255, 255));
    dc->SelectObject(Brush);
    CPen Pen(PS_SOLID, 1, RGB(220, 220, 220));
    dc->SelectObject(Pen);
    dc->Rectangle(DlgRect);
    Pen.DeleteObject();

    ReleaseDC(dc);
}

void DeviceStatusDlg::ItemBitMapPaint()
{
    CDC MyDC;

    CDC* pDC = mStatusMap.GetDC();
    MyDC.CreateCompatibleDC(pDC);
    CRect PicRect;
    mStatusMap.GetClientRect(PicRect);
    MyDC.SelectObject(mStatusBitMap);

    CRect DisRect(0, mShowStartIndex*mItemHeight, PicRect.Width(), (int)mAllItemNum*mItemHeight);
    if (DisRect.Height() > PicRect.Height())
    {
        DisRect.bottom = DisRect.top + PicRect.Height();
    }

    pDC->BitBlt(0, 0, PicRect.Width(), PicRect.Height(), &MyDC, DisRect.left, DisRect.top, SRCCOPY);

    MyDC.DeleteDC();
    mStatusMap.ReleaseDC(pDC);
}

void DeviceStatusDlg::CreateBitMap()
{
    CDC MyDC;
    CDC* dc = mStatusMap.GetDC();
    MyDC.CreateCompatibleDC(dc);
    CBitmap* OldBitMap = MyDC.SelectObject(mStatusBitMap);

    CRect PicRect;
    mStatusMap.GetClientRect(PicRect);
    MyDC.SelectObject(mPen);
    MyDC.SelectObject(mBrush);
    MyDC.Rectangle(PicRect);
    MyDC.SetBkMode(TRANSPARENT);

    for (size_t i = 0; i < mCategoryList.size(); i++)
    {
        mCategoryList[i]->Draw(&MyDC);
        mCategoryList[i]->DrawList(&MyDC);
    }

    MyDC.SelectObject(OldBitMap);
    MyDC.DeleteDC();
    mStatusMap.ReleaseDC(dc);
}

void DeviceStatusDlg::RefreshScroll()
{
    LONG ScrollMax = (LONG)mAllItemNum - (LONG)mDisplayItemNum;

    if (ScrollMax > 0)
    {
        mStatusScrollBar.SetScrollRange(0, ScrollMax);
    }
    else
    {
        mStatusScrollBar.SetScrollRange(0, 0);
        mShowStartIndex = 0;
    }
}

void DeviceStatusDlg::RefreshPicRect(void)
{
    CRect DlgRect;
    GetClientRect(DlgRect);
    mStatusMapRect = DlgRect;
    CRect ScrollBarRect;
    mStatusScrollBar.GetClientRect(ScrollBarRect);
    mDisplayItemNum = (mStatusMapRect.bottom - mStatusMapRect.top) / mItemHeight;
    mStatusMapRect.bottom = mStatusMapRect.top + (LONG)mDisplayItemNum*mItemHeight;
    mStatusMapRect.right -= ScrollBarRect.Width();
    mStatusMap.MoveWindow(mStatusMapRect);

    if (mShowStartIndex + mDisplayItemNum > mAllItemNum)
    {
        mShowStartIndex = (LONG)mAllItemNum - (LONG)mDisplayItemNum;
    }

    mShowStartIndex = max(mShowStartIndex, 0);

    ScrollBarRect.top = mStatusMapRect.top;
    ScrollBarRect.left = mStatusMapRect.right;
    ScrollBarRect.right = DlgRect.right;
    ScrollBarRect.bottom = mStatusMapRect.bottom;
    mStatusScrollBar.MoveWindow(ScrollBarRect);

    SAFE_DELETE(mStatusBitMap);
    mStatusBitMap = new CBitmap();
    int Height = mItemHeight*(int)mAllItemNum;
    if (Height < mStatusMapRect.Height())
        Height = mStatusMapRect.Height();
    CDC* dc = mStatusMap.GetDC();
    mStatusBitMap->CreateCompatibleBitmap(dc, mStatusMapRect.Width(), Height);
    mStatusMap.ReleaseDC(dc);
}

CRect DeviceStatusDlg::GetItemRect()
{
    CRect rect = mStatusMapRect;
    rect.top = (LONG)mAllItemNum*mItemHeight;
    rect.bottom = rect.top + mItemHeight + 1;
    return rect;
}

StatusCategory* DeviceStatusDlg::CreateCategory(CString Title)
{
    StatusCategory::CategoryParam CateParam;
    CateParam.Title = Title;
    CateParam.Font = &mCategoryFont;
    CateParam.Rect = GetItemRect();
    StatusCategory* Cate = new StatusCategory(CateParam);
    mAllItemNum++;
    return Cate;
}

StatusItem * DeviceStatusDlg::CreateItem(StatusItem::StatusParam & Param)
{
    Param.Rect = GetItemRect();
    mAllItemNum++;
    return new StatusItem(Param);
}

StatusItem * DeviceStatusDlg::CreateItem(CString Title, OcGenINode * Node, StatusItem::CallBkFunc Func)
{
    StatusItem::StatusParam Param;
    Param.Title = Title;
    Param.Font = &mItemFont;
    Param.Func = Func;
    Param.Node = Node;
    Param.ParentWnd = this;
    return CreateItem(Param);
}

StatusItem * DeviceStatusDlg::CreateItem(CString Title, StatusItem::CallBkFunc Func)
{
    OcGenINode* Node = NULL;
    if (mDevice)
        Node = mDevice->GetNodeMap()->GetNode(Title.GetBuffer());
    return CreateItem(Title, Node, Func);
}

void DeviceStatusDlg::CreateCategoryList(void)
{
    for (size_t i = 0; i < mCategoryList.size(); i++)
    {
        SAFE_DELETE(mCategoryList[i]);
    }
    std::vector<StatusCategory*>().swap(mCategoryList);

    mAllItemNum = 0;

    if (!mDevice)
        return;

    if (OcDeviceInfo::U3VDevice == mDevice->GetDeviceType())
        CreateUSBStatusList();
    else if (OcDeviceInfo::GigeDevice == mDevice->GetDeviceType())
    {
        CreateLocalNetWorkMessageList();
        CreateDeviceNetWorkMessageList();
    }

    CreateProtocolBaseStatusList();
    CreateStreamStatusList();
}

void DeviceStatusDlg::CreateUSBStatusList(void)
{
    StatusCategory* Cate = CreateCategory(_T("USB Information"));
    mCategoryList.push_back(Cate);

    StatusItem* Item;
    Item = CreateItem(_T("Device Name"), NULL, &DeviceStatusDlg::GetU3VDeviceName);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Speed"), NULL, &DeviceStatusDlg::GetU3VDeviceSpeed);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Max Current"), NULL, &DeviceStatusDlg::GetU3VDeviceMaxCurrent);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Device GUID"), NULL, &DeviceStatusDlg::GetU3VDeviceGUID);
    Cate->StatusItemList.push_back(Item);
}

void DeviceStatusDlg::CreateLocalNetWorkMessageList(void)
{
    StatusCategory* Cate = CreateCategory(_T("Local Network Information"));
    mCategoryList.push_back(Cate);

    StatusItem* Item;
    Item = CreateItem(_T("Description"), NULL, &DeviceStatusDlg::GetLocalNetworkDescription);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("MAC"), NULL, &DeviceStatusDlg::GetLocalNetworkMac);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("IP"), NULL, &DeviceStatusDlg::GetLocalNetworkIP);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Subnet Mask"), NULL, &DeviceStatusDlg::GetLocalNetworkSubnetMask);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Default Gateway"), NULL, &DeviceStatusDlg::GetLocalNetworkGateway);
    Cate->StatusItemList.push_back(Item);
}

void DeviceStatusDlg::CreateDeviceNetWorkMessageList(void)
{
    StatusCategory* Cate = CreateCategory(_T("Device Network Information"));
    mCategoryList.push_back(Cate);

    StatusItem* Item;
    Item = CreateItem(_T("MAC"), NULL, &DeviceStatusDlg::GetDeviceNetworkMac);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("IP"), NULL, &DeviceStatusDlg::GetDeviceNetworkIP);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Subnet Mask"), NULL, &DeviceStatusDlg::GetDeviceNetworkSubnetMask);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Default Gateway"), NULL, &DeviceStatusDlg::GetDeviceNetworkGateway);
    Cate->StatusItemList.push_back(Item);
}

void DeviceStatusDlg::CreateProtocolBaseStatusList(void)
{
    StatusCategory* Cate = CreateCategory(_T("Device Information"));
    mCategoryList.push_back(Cate);

    StatusItem* Item;
    Item = CreateItem(_T("DeviceVendorName"), &DeviceStatusDlg::GetDeviceVendorName);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("DeviceModelName"), &DeviceStatusDlg::GetDeviceModelName);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("DeviceFamilyName"), &DeviceStatusDlg::GetDeviceFamilyName);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("DeviceManufacturerInfo"), &DeviceStatusDlg::GetDeviceManufacturerInfo);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("DeviceVersion"), &DeviceStatusDlg::GetDeviceVersion);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("DeviceSerialNumber"), &DeviceStatusDlg::GetDeviceSerialNumber);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("DeviceUserID"), &DeviceStatusDlg::GetDeviceUserID);
    Cate->StatusItemList.push_back(Item);
}

void DeviceStatusDlg::CreateStreamStatusList(void)
{
    StatusCategory* Cate = CreateCategory(_T("Stream Information"));
    mCategoryList.push_back(Cate);

    StatusItem* Item;
    Item = CreateItem(_T("Pixel Format"), NULL, &DeviceStatusDlg::GetStreamPixelFormat);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Resolution"), NULL, &DeviceStatusDlg::GetStreamResolution);
    Cate->StatusItemList.push_back(Item);
    
    Item = CreateItem(_T("Offset XY"), NULL, &DeviceStatusDlg::GetStreamStartPos);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Frame Counter"), NULL, &DeviceStatusDlg::GetStreamFrameCounter);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Currect Ready Frame Counter"), NULL, &DeviceStatusDlg::GetStreamReadyFrameCounter);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Error Frame Counter"), NULL, &DeviceStatusDlg::GetStreamErrorFrameCounter);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Band Width"), NULL, &DeviceStatusDlg::GetStreamBandWidth);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Input Frame Rate"), NULL, &DeviceStatusDlg::GetStreamInputFps);
    Cate->StatusItemList.push_back(Item);

    Item = CreateItem(_T("Output Frame Rate"), NULL, &DeviceStatusDlg::GetStreamOutputFps);
    Cate->StatusItemList.push_back(Item);

    if (OcDeviceInfo::GigeDevice == mDevice->GetDeviceType())
    {
        Item = CreateItem(_T("Resend Request Count"), NULL, &DeviceStatusDlg::GetStreamResendRequestCount);
        Cate->StatusItemList.push_back(Item);

        Item = CreateItem(_T("Resend Request Packet Count"), NULL, &DeviceStatusDlg::GetStreamResendRequestPacketCount);
        Cate->StatusItemList.push_back(Item);

        Item = CreateItem(_T("Resend Recover Packet Count"), NULL, &DeviceStatusDlg::GetStreamResendRecoverPacketCount);
        Cate->StatusItemList.push_back(Item);
    }
}

void DeviceStatusDlg::GetU3VDeviceName(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mDevice)
        return;

    OcU3VDeviceInfo* Info = dynamic_cast<OcU3VDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    Param->Value = Info->GetDeviceName().GetWchar();
}

void DeviceStatusDlg::GetU3VDeviceSpeed(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");

    OcU3VDeviceInfo* Info = dynamic_cast<OcU3VDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcU3VDeviceInfo::UsbSpeed Type = Info->GetUsbSpeedType();
    if (OcU3VDeviceInfo::UsbSuperSpeed == Type)
        Param->Value = _T("Super Speed");
    else if (OcU3VDeviceInfo::UsbHighSpeed == Type)
        Param->Value = _T("High Speed");
}

void DeviceStatusDlg::GetU3VDeviceMaxCurrent(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcU3VDeviceInfo* Info = dynamic_cast<OcU3VDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    Param->Value.Format(_T("%.04f A"), Info->GetMaxElectricCurrent());
}

void DeviceStatusDlg::GetU3VDeviceGUID(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcU3VDeviceInfo* Info = dynamic_cast<OcU3VDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    Param->Value.Format(_T("%s"), Info->GetGUID().GetWchar());
}

void DeviceStatusDlg::GetLocalNetworkDescription(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    Param->Value = Info->GetLocalNetworkDescription().GetWchar();
}

void DeviceStatusDlg::GetLocalNetworkMac(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetLocalNetworkConfig(Config);

    Param->Value = Config.MAC.GetWchar();
}

void DeviceStatusDlg::GetLocalNetworkIP(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetLocalNetworkConfig(Config);

    Param->Value = Config.IP.GetWchar();
}

void DeviceStatusDlg::GetLocalNetworkSubnetMask(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetLocalNetworkConfig(Config);

    Param->Value = Config.SubnetMask.GetWchar();
}

void DeviceStatusDlg::GetLocalNetworkGateway(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetLocalNetworkConfig(Config);

    Param->Value = Config.Gateway.GetWchar();
}

void DeviceStatusDlg::GetDeviceNetworkMac(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetDeviceNetworkConfig(Config);

    Param->Value = Config.MAC.GetWchar();
}

void DeviceStatusDlg::GetDeviceNetworkIP(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetDeviceNetworkConfig(Config);

    Param->Value = Config.IP.GetWchar();
}

void DeviceStatusDlg::GetDeviceNetworkSubnetMask(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetDeviceNetworkConfig(Config);

    Param->Value = Config.SubnetMask.GetWchar();
}

void DeviceStatusDlg::GetDeviceNetworkGateway(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    OcGigeDeviceInfo* Info = dynamic_cast<OcGigeDeviceInfo*>(mDevice->GetDeviceInfo());
    if (!Info)
        return;

    OcGigeDeviceInfo::NetworkConfig Config;
    Info->GetDeviceNetworkConfig(Config);

    Param->Value = Config.Gateway.GetWchar();
}

void DeviceStatusDlg::GetDeviceVendorName(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetManufacturerName().GetWchar();
}

void DeviceStatusDlg::GetDeviceModelName(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetModelName().GetWchar();
}

void DeviceStatusDlg::GetDeviceFamilyName(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetFamilyName().GetWchar();
}

void DeviceStatusDlg::GetDeviceManufacturerInfo(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetManufacturerInfo().GetWchar();
}

void DeviceStatusDlg::GetDeviceVersion(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetDeviceVersion().GetWchar();
}

void DeviceStatusDlg::GetDeviceSerialNumber(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetSerialNumber().GetWchar();
}

void DeviceStatusDlg::GetDeviceUserID(StatusItem::FunInParam * Param)
{
    Param->Value = mDevice->GetDeviceInfo()->GetUserDefinedName().GetWchar();
}

void DeviceStatusDlg::GetStreamPixelFormat(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid ||!mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%08X"), mPixelFormat);
}

void DeviceStatusDlg::GetStreamResolution(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%d*%d"), mImageResolution[0], mImageResolution[1]);
}

void DeviceStatusDlg::GetStreamStartPos(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("[%d,%d]"), mImageStartPosition[0], mImageStartPosition[1]);
}

void DeviceStatusDlg::GetStreamFrameCounter(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%d"), mDevice->GetStream()->GetStreamFrameCounter());
}

void DeviceStatusDlg::GetStreamReadyFrameCounter(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%d"), mDevice->GetStream()->GetCurEffectBufferCount());
}

void DeviceStatusDlg::GetStreamErrorFrameCounter(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%d"), mDevice->GetStream()->GetStreamErrorFrameCounter());
}

void DeviceStatusDlg::GetStreamBandWidth(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%.02f Mbps"), mDevice->GetStream()->GetStreamBandwidth());
}

void DeviceStatusDlg::GetStreamInputFps(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%.02f"), mDevice->GetStream()->GetStreamFrameRate());
}

void DeviceStatusDlg::GetStreamOutputFps(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    Param->Value.Format(_T("%.02f"), mOutputFps);
}

void DeviceStatusDlg::GetStreamResendRequestCount(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    OcGigeStream* GigeStream = dynamic_cast<OcGigeStream*>(mDevice->GetStream());
    if (!GigeStream)
        return;

    Param->Value.Format(_T("%d"), GigeStream->GetResendRequestCount());
}

void DeviceStatusDlg::GetStreamResendRequestPacketCount(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    OcGigeStream* GigeStream = dynamic_cast<OcGigeStream*>(mDevice->GetStream());
    if (!GigeStream)
        return;

    Param->Value.Format(_T("%d"), GigeStream->GetResendRequestPacketCount());
}

void DeviceStatusDlg::GetStreamResendRecoverPacketCount(StatusItem::FunInParam * Param)
{
    Param->Value = _T("");
    if (!mStreamInfoValid || !mDevice || !mDevice->IsStreamOpen())
        return;

    OcGigeStream* GigeStream = dynamic_cast<OcGigeStream*>(mDevice->GetStream());
    if (!GigeStream)
        return;

    Param->Value.Format(_T("%d"), GigeStream->GetResendRecoverPacketCount());
}






