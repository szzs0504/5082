// DebugCommunicationDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DebugCommunicationDlg.h"
#include "afxdialogex.h"
#include "CaptureCardCtrlDlg.h"

// DebugCommunicationDlg 对话框

IMPLEMENT_DYNAMIC(DebugCommunicationDlg, CDialog)

DebugCommunicationDlg::DebugCommunicationDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_DEBUG_COMMUNICATION, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mItemSpacing = 5;
    mBoundaryPos = 300;
    OnInitFinish = false;

    mPortCurSel = 0;
    mEventCurSel = 0;
    mInputFormatCurSel = 1;
    mOutputFormatCurSel = 1;
    mEntryCurCheck = 1;
    mNewLineCurCheck = 1;
    mSendEditString = "";
    mCardDlg = NULL;
    mDeviceSelDlg = NULL;
}

DebugCommunicationDlg::~DebugCommunicationDlg()
{
    SAFE_DELETE(mDeviceSelDlg);
}

void DebugCommunicationDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_BUTTOND_DEBUGCOM_SEND, mSendButton);
    DDX_Control(pDX, IDC_BUTTON__DEBUGCOM_CLEARSCREEN, mClearScreenButton);
    DDX_Control(pDX, IDC_COMBO_DEBUGCOM_PORTSEL, mPortSelCombo);
    DDX_Control(pDX, IDC_COMBO_DEBUGCOM_EVENTSEL, mEventSelCombo);
    DDX_Control(pDX, IDC_COMBO_DEBUGCOM_INPUTFORMAT, mInputFormatCombo);
    DDX_Control(pDX, IDC_COMBO_DEBUGCOM_OUTPUTFORMAT, mOutputFormatCombo);
    DDX_Control(pDX, IDC_EDIT_DEBUGCOM_INPUT, mSendEdit);
    DDX_Control(pDX, IDC_EDIT_DEBUGCOM_OUTPUT, mDisplayEdit);
    DDX_Control(pDX, IDC_STATIC_DEBUG_CONTROL, mStaticControl);
    DDX_Control(pDX, IDC_STATIC_DEBUG_INPUT, mStaticInput);
    DDX_Control(pDX, IDC_STATIC_DEBUG_DISPLAY, mStaticDisplay);
    DDX_Control(pDX, IDC_CHECK_DEBUG_ENTER, mEntryCheck);
    DDX_Control(pDX, IDC_CHECK_DEBUG_NEWLINE, mNewLineCheck);
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DebugCommunicationDlg, CDialog)
    ON_BN_CLICKED(IDC_BUTTOND_DEBUGCOM_SEND, &DebugCommunicationDlg::OnBnClickedButtondDebugcomSend)
    ON_CBN_SELCHANGE(IDC_COMBO_DEBUGCOM_PORTSEL, &DebugCommunicationDlg::OnCbnSelchangeComboDebugcomPortsel)
    ON_BN_CLICKED(IDC_BUTTON__DEBUGCOM_CLEARSCREEN, &DebugCommunicationDlg::OnBnClickedButton)
    ON_WM_PAINT()
    ON_MESSAGE(WM_DEVICEDISCONNECT, &DebugCommunicationDlg::OnDeviceDisconnect)
    ON_CBN_SELCHANGE(IDC_COMBO_DEBUGCOM_EVENTSEL, &DebugCommunicationDlg::OnCbnSelchangeComboDebugcomEventsel)
    ON_MESSAGE(WM_DEBUGMSGREFRESH, &DebugCommunicationDlg::OnDebugmsgrefresh)
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
END_MESSAGE_MAP()


// DebugCommunicationDlg 消息处理程序


void DebugCommunicationDlg::OnGenICamEvent(OcDevice * SDevice, OcGenIEventCallBack::EventParam Event)
{
    if (Event.EventId != mEventID)
        return;

    char Buffer[1024] = { 0 };

    mEditBufferMutex.lock();
    
    if (!IsWindow(GetSafeHwnd()) || Event.BufferSize >= sizeof(Buffer))
    {
        mEditBufferMutex.unlock();
        return;
    }
    
    memcpy_s(Buffer, sizeof(Buffer)-1, Event.EventDataBuffer, Event.BufferSize);

    mDebugBufList.push_back(OcString(Buffer));

    if (1 == mDebugBufList.size())
        PostMessage(WM_DEBUGMSGREFRESH);

    mEditBufferMutex.unlock();
}

void DebugCommunicationDlg::OnGenICamEvent(OcCaptureCard * SCaptureCard, EventParam Event)
{
    if (Event.EventId != mEventID)
        return;

    char Buffer[1024] = { 0 };

    mEditBufferMutex.lock();

    if (!IsWindow(GetSafeHwnd()) || Event.BufferSize >= sizeof(Buffer))
    {
        mEditBufferMutex.unlock();
        return;
    }

    memcpy_s(Buffer, sizeof(Buffer) - 1, Event.EventDataBuffer, Event.BufferSize);

    mDebugBufList.push_back(OcString(Buffer));

    if (1 == mDebugBufList.size())
        PostMessage(WM_DEBUGMSGREFRESH);

    mEditBufferMutex.unlock();
}

void DebugCommunicationDlg::PortStateIni()
{
    mPortSelCombo.ResetContent();

    if (!mNodeMap)
    {
        return;
    }

    OcGenIEnumeration* PortSel = mNodeMap->GetEnumReg("DebugPortSelector");
    if (!PortSel)
    {
        PortSel = mNodeMap->GetEnumReg("PortSelect");
        if (!PortSel)
            return;
    }

    size_t Count = PortSel->GetEntryCount();
    const OcGenIEnumEntry* Entry;
    int Index = 0;
    for (size_t i = 0; i < Count; i++)
    {
        Entry = PortSel->GetEntry(i);
        if (!Entry)
        {
            return;
        }

        if (!Entry->IsAvailable())
            continue;
        
        OcString EntryName;
        Entry->GetValue(EntryName);
        mPortSelCombo.InsertString(Index++, EntryName.GetWchar());
    }

    mPortSelCombo.SetCurSel(mPortCurSel);
    mPortSelCombo.GetWindowText(mPortName);

    PortStateRefresh();
}

void DebugCommunicationDlg::EventStateIni()
{
    mEventSelCombo.ResetContent();

    if (!mNodeMap)
    {
        return;
    }

    OcGenIEnumeration* PortSel = mNodeMap->GetEnumReg("EventSelector");
    if (!PortSel)
    {
        return;
    }

    size_t Count = PortSel->GetEntryCount();
    const OcGenIEnumEntry* Entry;
    int Index = 0;
    for (size_t i = 0; i < Count; i++)
    {
        Entry = PortSel->GetEntry(i);
        if (!Entry)
        {
            return;
        }

        if (!Entry->IsAvailable())
            continue;

        OcString EntryName;
        Entry->GetValue(EntryName);
        mEventSelCombo.InsertString(Index++, EntryName.GetWchar());
    }

    mEventSelCombo.SetCurSel(mEventCurSel);
    mEventSelCombo.GetWindowText(mEventName);

    EventStateRefresh();
}

void DebugCommunicationDlg::PortStateRefresh()
{
    if (!mNodeMap || _T("") == mPortName)
    {
        mSendEnable = false;
        return;
    }

    mDownStreamData = mNodeMap->GetRegisterReg((LPCTSTR)(mPortName + _T("DownBuffer")));
    if (NULL == mDownStreamData)
    {
        mSendEnable = false;
        return;
    }

    mDownStreamDataSize = mDownStreamData->GetLength();

    mSendEnable = true;
}

void DebugCommunicationDlg::EventStateRefresh()
{
    if (NULL == mNodeMap || _T("") == mEventName)
        return;

    if (mEventAvailable)
        mEventAvailable->SetValue("Off");

    mNodeMap->UnregisterEventCallBack(this);

    OcGenIInteger* EventDataUpData = mNodeMap->GetIntegerReg((LPCTSTR)(_T("Event") + mEventName));
    if (NULL == EventDataUpData)
        return;
    EventDataUpData->GetValue(mEventID);

    mEventAvailable = mNodeMap->GetEnumReg((LPCTSTR)(_T("Event") + mEventName + _T("Available")));
    if (NULL == mEventAvailable)
        return;

    mNodeMap->RegisterEventCallBack(this, (uint16_t)mEventID);
    mEventAvailable->SetValue("On");
}

bool DebugCommunicationDlg::ChgStringToHex(char * Str, UINT8 * Hex, int BufferSize, int * Size)
{
    char Temp[4] = { 0 };
    int64_t Len = strlen(Str);
    int64_t SaveCnt = 0;

    *Size = 0;

    while (Len)
    {
        SaveCnt = 0;
        while (Len)
        {
            if (*Str >= '0' && *Str <= '9')
            {
                Temp[SaveCnt++] = *Str;
            }
            else if (*Str >= 'a' && *Str <= 'f')
            {
                Temp[SaveCnt++] = *Str;
            }
            else if (*Str >= 'A' && *Str <= 'F')
            {
                Temp[SaveCnt++] = *Str;
            }

            Len--;
            Str++;

            if (SaveCnt == 2)
            {
                break;
            }
        }

        if (SaveCnt != 2)
        {
            CreateAttentionBox(_T("The input data length is not even!"));
            return false;
        }

        if (Size[0] >= BufferSize)
            return false;

        *Hex = (UINT8)strtol(Temp, NULL, 16);
        Hex++;
        Size[0]++;
    }

    return true;
}

void DebugCommunicationDlg::GetSelLineID(int & Start, int & End)
{
    int StartChar, EndChar;
    mSendEdit.GetSel(StartChar, EndChar);

    Start = mSendEdit.LineFromChar(StartChar);
    End = mSendEdit.LineFromChar(EndChar);
}


bool DebugCommunicationDlg::SendOneLineCmd(int LineNum)
{
#define MAX_BUFFERSIZE (512)

    if (mSendEdit.LineLength(LineNum) >= MAX_BUFFERSIZE-4)
    {
        OcString Msg;
        Msg.Format("Line(%d) length is larger than %d.", LineNum, MAX_BUFFERSIZE-1-4);
        CreateAttentionBox(Msg.GetWchar());
        return false;
    }

    TCHAR Cmd[MAX_BUFFERSIZE] = { 0 };
    int CharNum = mSendEdit.GetLine(LineNum, (LPTSTR)Cmd, MAX_BUFFERSIZE-1-4);

    OcString OcSendTxt = CString(Cmd, CharNum);
    UINT8 UCharSendTxt[MAX_BUFFERSIZE] = { 0 };

    if (1 == mInputFormatCombo.GetCurSel())
    {
        //ACSII发送
        CharNum = (int)OcSendTxt.GetLength();
        memcpy_s((char*)UCharSendTxt + 4, MAX_BUFFERSIZE - 4, OcSendTxt.GetChar(), CharNum);
        //UCharSendTxt[4 + CharNum] = 0;
        //CharNum++;
    }
    else
    {
        if (true != ChgStringToHex((char*)OcSendTxt.GetChar(), UCharSendTxt + 4, MAX_BUFFERSIZE - 4, &CharNum))
        {
            return false;
        }
    }

    if (CharNum + 6 > (int)mDownStreamDataSize)
    {
        OcString Msg;
        Msg.Format("Send data length is larger than buffer size.");
        CreateAttentionBox(Msg.GetWchar());
        return false;
    }

    if (1 == mEntryCheck.GetCheck())
    {
        UCharSendTxt[CharNum + 4] = '\r';
        CharNum++;
    }

    if (1 == mNewLineCheck.GetCheck())
    {
        UCharSendTxt[CharNum + 4] = '\n';
        CharNum++;
    }

    if (1 == mInputFormatCombo.GetCurSel())
    {
        //ACSII发送
        UCharSendTxt[4 + CharNum] = 0;
        CharNum++;
    }

    memcpy_s(UCharSendTxt, MAX_BUFFERSIZE, &CharNum, 4);
    mDownStreamData->Set(UCharSendTxt, CharNum + 4);

    return true;
}

void DebugCommunicationDlg::CalcItemRect()
{
    CRect DlgRect;
    GetClientRect(DlgRect);

    if (mBoundaryPos + mBoundaryMin > DlgRect.Height())
        mBoundaryPos = DlgRect.Height() - mBoundaryMin;
    else if (mBoundaryPos < mBoundaryMin)
        mBoundaryPos = mBoundaryMin;

    CRect StaticControlRect;
    LONG HeightOffset;
    mStaticControl.GetWindowRect(StaticControlRect);
    ScreenToClient(StaticControlRect);
    StaticControlRect.left = DlgRect.left + mItemSpacing;
    StaticControlRect.right = DlgRect.right - mItemSpacing;
    HeightOffset = DlgRect.bottom - mItemSpacing - StaticControlRect.bottom;
    StaticControlRect.InflateRect(0, -HeightOffset, 0, HeightOffset);
    mStaticControl.MoveWindow(StaticControlRect);
    
    ControlItmeMove(GetDlgItem(IDC_STATIC_DEBUG_PORTSEL), HeightOffset);
    ControlItmeMove(&mPortSelCombo, HeightOffset);
    ControlItmeMove(GetDlgItem(IDC_STATIC_DEBUG_EVENTSEL), HeightOffset);
    ControlItmeMove(&mEventSelCombo, HeightOffset);
    ControlItmeMove(GetDlgItem(IDC_STATIC_DEBUG_INPUTFORMAT), HeightOffset);
    ControlItmeMove(&mInputFormatCombo, HeightOffset);
    ControlItmeMove(GetDlgItem(IDC_STATIC_DEBUG_OUTPUTFORMAT), HeightOffset);
    ControlItmeMove(&mOutputFormatCombo, HeightOffset);
    ControlItmeMove(GetDlgItem(IDC_CHECK_DEBUG_ENTER), HeightOffset);
    ControlItmeMove(GetDlgItem(IDC_CHECK_DEBUG_NEWLINE), HeightOffset);
    ControlItmeMove(&mSendButton, HeightOffset);
    ControlItmeMove(&mClearScreenButton, HeightOffset);

    CRect StaticInputRect;
    StaticInputRect.left = StaticControlRect.left;
    StaticInputRect.right = StaticControlRect.right;
    StaticInputRect.top = DlgRect.bottom - mBoundaryPos + 2;
    StaticInputRect.bottom = StaticControlRect.top - 4;
    mStaticInput.MoveWindow(StaticInputRect);

    CRect EditRect;
    EditRect = StaticInputRect;
    EditRect.InflateRect(-mItemSpacing, -mItemSpacing-10, -mItemSpacing, -mItemSpacing);
    mSendEdit.MoveWindow(EditRect);

    CRect StaticDisplayRect;
    StaticDisplayRect.left = StaticControlRect.left;
    StaticDisplayRect.right = StaticControlRect.right;
    StaticDisplayRect.top = mItemSpacing - 10;
    StaticDisplayRect.bottom = DlgRect.bottom - mBoundaryPos - 2;
    mStaticDisplay.MoveWindow(StaticDisplayRect);

    EditRect = StaticDisplayRect;
    EditRect.InflateRect(-mItemSpacing, -mItemSpacing - 10, -mItemSpacing, -mItemSpacing);
    mDisplayEdit.MoveWindow(EditRect);

    mMouseCheckRect = StaticDisplayRect;
    mMouseCheckRect.top = DlgRect.bottom - mBoundaryPos - 3;
    mMouseCheckRect.bottom = DlgRect.bottom - mBoundaryPos + 3;;
}

void DebugCommunicationDlg::ControlItmeMove(CWnd* Item, LONG HeightOffset)
{
    CRect rect;
    Item->GetWindowRect(rect);
    ScreenToClient(rect);
    rect.InflateRect(0, -HeightOffset, 0, HeightOffset);
    Item->MoveWindow(rect);
}

void DebugCommunicationDlg::RedrawItem()
{
    mStaticControl.RedrawWindow();
    mStaticInput.RedrawWindow();
    mStaticDisplay.RedrawWindow();
}

BOOL DebugCommunicationDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    mDevice = NULL;
    mNodeMap = NULL;
    mPortName = "";
    mSendEnable = false;
    mDownStreamData = NULL;
    mEventID = 0;
    mEventAvailable = NULL;
    mDownStreamDataSize = 0;
    std::vector<OcString>().swap(mDebugBufList);

    if (mDeviceSelDlg)
    {
        mDevice = mDeviceSelDlg->mSelectWindow.Device;
        mNodeMap = mDevice->GetNodeMap();
        SetWindowText(_T("Debug Communication") + mDeviceSelDlg->GetTitle());
    }
    else if (mCardDlg)
    {
        mNodeMap = mCardDlg->GetCurSelNodeMap();
        SetWindowText(_T("Debug Communication For Capture Card"));
    }

    PortStateIni();
    EventStateIni();

    mInputFormatCombo.InsertString(0, _T("HEX"));
    mInputFormatCombo.InsertString(1, _T("ACSII"));
    mInputFormatCombo.SetCurSel(mInputFormatCurSel);

    mOutputFormatCombo.InsertString(0, _T("HEX"));
    mOutputFormatCombo.InsertString(1, _T("ACSII"));
    mOutputFormatCombo.SetCurSel(mOutputFormatCurSel);

    mEntryCheck.SetCheck(mEntryCurCheck);
    mNewLineCheck.SetCheck(mNewLineCurCheck);

    mSendEdit.SetWindowText(mSendEditString);

    CRect rect;
    mStaticControl.GetWindowRect(rect);
    ScreenToClient(rect);
    mItemSpacing = rect.left;
    GetClientRect(rect);
    mBoundaryPos = rect.Height() / 2;
    mBoundaryMin = mBoundaryPos;
    OnInitFinish = true;
    mMouseDraging = false;

    CalcItemRect();

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void DebugCommunicationDlg::OnBnClickedButtondDebugcomSend()
{
    // TODO: 在此添加控件通知处理程序代码

    if (!mDownStreamData)
        return;

    int StartLine, EndLine;
    GetSelLineID(StartLine, EndLine);

    for (int i = StartLine; i <= EndLine; i++)
    {
        if (!SendOneLineCmd(i))
            break;
    }
}


void DebugCommunicationDlg::OnCbnSelchangeComboDebugcomPortsel()
{
    // TODO: 在此添加控件通知处理程序代码
    if (!mNodeMap)
        return;

    mPortSelCombo.GetWindowText(mPortName);
    PortStateRefresh();
}


void DebugCommunicationDlg::OnBnClickedButton()
{
    // TODO: 在此添加控件通知处理程序代码
    mDisplayEdit.SetSel(0, 0);
    mDisplayEdit.SetWindowText(_T(""));
}


void DebugCommunicationDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 __super::OnPaint()

    RedrawItem();
    mSendButton.EnableWindow(mSendEnable);
}


afx_msg LRESULT DebugCommunicationDlg::OnDeviceDisconnect(WPARAM wParam, LPARAM lParam)
{
    if (mDevice != (OcDevice*)wParam)
        return 0;

    CloseAllAttentiongDlg();

    mNodeMap = NULL;
    PostMessage(WM_CLOSE);
    return 0;
}


void DebugCommunicationDlg::OnCbnSelchangeComboDebugcomEventsel()
{
    // TODO: 在此添加控件通知处理程序代码
    mEventSelCombo.GetWindowText(mEventName);

    if (!mNodeMap)
        return;

    EventStateRefresh();
    OnBnClickedButton();
}


void DebugCommunicationDlg::OnCancel()
{
    // TODO: 在此添加专用代码和/或调用基类
    CloseAllAttentiongDlg();

    mPortCurSel = mPortSelCombo.GetCurSel();
    mEventCurSel = mEventSelCombo.GetCurSel();
    mInputFormatCurSel = mInputFormatCombo.GetCurSel();
    mOutputFormatCurSel = mOutputFormatCombo.GetCurSel();
    mEntryCurCheck = mEntryCheck.GetCheck();
    mNewLineCurCheck = mNewLineCheck.GetCheck();
    mSendEdit.GetWindowText(mSendEditString);

    mEditBufferMutex.lock();
    if (mNodeMap)
    {
        if (mEventAvailable)
            mEventAvailable->SetValue("Off");
        mNodeMap->UnregisterEventCallBack(this);
    }

    SAFE_DELETE(mDeviceSelDlg);

    __super::OnCancel();
    DestroyWindow();
    OnInitFinish = false;
    mEditBufferMutex.unlock();
}


afx_msg LRESULT DebugCommunicationDlg::OnDebugmsgrefresh(WPARAM wParam, LPARAM lParam)
{
    mEditBufferMutex.lock();

    for (size_t Index = 0; Index < mDebugBufList.size(); Index++)
    {
        if (1 == mOutputFormatCombo.GetCurSel())
        {
            //ACSII显示
            mDisplayEdit.SetRedraw(FALSE);//防止闪烁
            int Len = mDisplayEdit.GetWindowTextLength();
            mDisplayEdit.SetSel(Len, Len);//将插入光标放在最后
            CString Str(mDebugBufList[Index].GetChar());
            mDisplayEdit.ReplaceSel(Str);
            mDisplayEdit.LineScroll(mDisplayEdit.GetLineCount());
            mDisplayEdit.SetRedraw(TRUE);
        }
        else
        {
            //HEX显示
            mDisplayEdit.SetRedraw(FALSE);//防止闪烁
            int Len = mDisplayEdit.GetWindowTextLength();
            mDisplayEdit.SetSel(Len, Len);//将插入光标放在最后

            CString Str, Temp;
            const char *Data = mDebugBufList[Index].GetChar();
            for (uint32_t i = 0; i < mDebugBufList[Index].GetLength(); i++)
            {
                Temp.Format(_T("%02X "), Data[i]);
                Str += Temp;
            }

            mDisplayEdit.ReplaceSel(Str);
            mDisplayEdit.LineScroll(mDisplayEdit.GetLineCount());
            mDisplayEdit.SetRedraw(TRUE);
        }
    }

    std::vector<OcString>().swap(mDebugBufList);

    mEditBufferMutex.unlock();

    return 0;
}


void DebugCommunicationDlg::OnSize(UINT nType, int cx, int cy)
{
    __super::OnSize(nType, cx, cy);

    // TODO: 在此处添加消息处理程序代码
    if (nType == SIZE_RESTORED || nType == SIZE_MAXIMIZED)//窗体大小发生变动。处理函数resize
    {
        if (!OnInitFinish)
            return;

        CalcItemRect();
        Invalidate();
    }
}


void DebugCommunicationDlg::OnGetMinMaxInfo(MINMAXINFO* lpMMI)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    lpMMI->ptMinTrackSize.x = 800;
    lpMMI->ptMinTrackSize.y = 500;

    __super::OnGetMinMaxInfo(lpMMI);
}


void DebugCommunicationDlg::OnMouseMove(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值

    if (mMouseDraging)
    {
        HCURSOR hCur = LoadCursor(NULL, IDC_SIZENS);
        ::SetCursor(hCur);

        CRect MoveRect;
        GetClientRect(MoveRect);
        LONG NewPos = MoveRect.bottom - point.y;
        MoveRect.InflateRect(0, -mBoundaryMin, 0, -mBoundaryMin);
        if (NewPos < MoveRect.top)
            NewPos = MoveRect.top;
        else if (NewPos > MoveRect.bottom)
            NewPos = MoveRect.bottom;

        if (mBoundaryPos != NewPos)
        {
            mBoundaryPos = NewPos;
            PostMessage(WM_SIZE);
        }

    }
    else if (mMouseDraging || mMouseCheckRect.PtInRect(point))
    {
        HCURSOR hCur = LoadCursor(NULL, IDC_SIZENS);
        ::SetCursor(hCur);
    }

    __super::OnMouseMove(nFlags, point);
}


void DebugCommunicationDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    if (mMouseCheckRect.PtInRect(point))
    {
        HCURSOR hCur = LoadCursor(NULL, IDC_SIZENS);
        ::SetCursor(hCur);
        mMouseDraging = true;
        SetCapture();
    }

    __super::OnLButtonDown(nFlags, point);
}


void DebugCommunicationDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    mMouseDraging = false;
    ReleaseCapture();

    __super::OnLButtonUp(nFlags, point);
}
