
// OCTDlg.cpp : ʵ���ļ�
//

#include "stdafx.h"
#include "OCT.h"
#include "OCTDlg.h"
#include "afxdialogex.h"

// ����Ӧ�ó��򡰹��ڡ��˵���� CAboutDlg �Ի���

class CAboutDlg : public CDialog
{
public:
    CAboutDlg();

// �Ի�������
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ABOUTBOX };
#endif

    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV ֧��

// ʵ��
protected:
    DECLARE_MESSAGE_MAP()
private:
    HICON m_hIcon;
    virtual BOOL OnInitDialog();
};

CAboutDlg::CAboutDlg() : CDialog(IDD_ABOUTBOX)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


BOOL CAboutDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  �ڴ����Ӷ���ĳ�ʼ��
    SetIcon(m_hIcon, TRUE);            // ���ô�ͼ��
    SetIcon(m_hIcon, FALSE);        // ����Сͼ��


    return TRUE;  // return TRUE unless you set the focus to a control
                  // �쳣: OCX ����ҳӦ���� FALSE
}


// COCTDlg �Ի���
COCTDlg::COCTDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_OCT_DIALOG, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    OnInitFinish = false;
    mItemSpacing = 5;
    mDlgMinWidth = 800;
    mDlgMinHeight = 600;
    mShortCutHeight = 35;
    mTabMainStatusDlgWidth = 200;
    mTabDlgWidthPersent = 0.25;
    mMouseDraging = false;
    mGenICamMenuDlg = NULL;
    mEmptyDlg = NULL;
    mDeviceStatusEmptyDlg = NULL;
    mDebugDlg = NULL;
    mCardDlg = NULL;
}

COCTDlg::~COCTDlg()
{
    SAFE_DELETE(mEmptyDlg);
    SAFE_DELETE(mDeviceStatusEmptyDlg);
    SAFE_DELETE(mCardDlg);
}

void COCTDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_TAB_MAIN_STATUS, mTabMainStatus);
    DDX_Control(pDX, IDC_STATIC_MAIN_DIAPLAY, mDisplayGroupBox);
    DDX_Control(pDX, IDC_EDIT_MAIN_STREAMMSG, mStreamMsg);
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(COCTDlg, CDialog)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_COMMAND(ID_FILE_EXIT, &COCTDlg::OnFileExit)
    ON_WM_CTLCOLOR()
    ON_COMMAND(ID_WINDOWS_1, &COCTDlg::OnMenuControlWindows_1)
    ON_COMMAND(ID_WINDOWS_2, &COCTDlg::OnMenuControlWindows_2)
    ON_COMMAND(ID_WINDOWS_4, &COCTDlg::OnMenuControlWindows_4)
    ON_WM_INITMENU()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_ERASEBKGND()
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_MAIN_STATUS, &COCTDlg::OnTcnSelchangeTabMainStatus)
    ON_COMMAND(ID_FRAMERATE_30HZ, &COCTDlg::OnFramerate30hz)
    ON_COMMAND(ID_FRAMERATE_60HZ, &COCTDlg::OnFramerate60hz)
    ON_COMMAND(ID_FRAMERATE_1HZ, &COCTDlg::OnFramerate1hz)
    ON_COMMAND(ID_FRAMERATE_0HZ, &COCTDlg::OnFramerate0hz)
    ON_COMMAND(ID_CONTROL_FILETRANSFER, &COCTDlg::OnControlFiletransfer)
    ON_COMMAND(ID_CONTROL_DEBUGCOMMUNICATION, &COCTDlg::OnControlDebugcommunication)
    ON_COMMAND(ID_CONTROL_SAVEXMLFILE, &COCTDlg::OnControlSavexmlfile)
    ON_COMMAND(ID_CONTROL_AUTOCONNECT, &COCTDlg::OnControlAutoconnect)
    ON_COMMAND(ID_BAYER_NORMAL, &COCTDlg::OnBayerNormal)
    ON_COMMAND(ID_BAYER_VARIABLENUMBEROFGRADIENTS, &COCTDlg::OnBayerVariablenumberofgradients)
    ON_COMMAND(ID_BAYER_EDGE, &COCTDlg::OnBayerEdge)
    ON_MESSAGE(WM_STREAMMSGREFRESH, &COCTDlg::OnStreammsgrefresh)
    ON_EN_SETFOCUS(IDC_EDIT_MAIN_STREAMMSG, &COCTDlg::OnEnSetfocusEditMainStreammsg)
    ON_COMMAND(ID_CONTROL_SETTING, &COCTDlg::OnControlSetting)
    ON_COMMAND(ID_HELP_ABOUT, &COCTDlg::OnHelpAbout)
    ON_COMMAND(ID_CONTROL_CROSSNETWORKSETTING, &COCTDlg::OnControlCrossnetworksetting)
    ON_COMMAND(ID_CONTROL_CAPTUREOPTION, &COCTDlg::OnControlCaptureoption)
    ON_COMMAND(ID_CONTROL_CAPTURECARDSETTING, &COCTDlg::OnControlCapturecardsetting)
    ON_MESSAGE(WM_STOPSTREAMMSGREFRESH, &COCTDlg::OnStopstreammsgrefresh)
END_MESSAGE_MAP()


// COCTDlg ��Ϣ��������

BOOL COCTDlg::OnInitDialog()
{
    CDialog::OnInitDialog();


    // ��������...���˵������ӵ�ϵͳ�˵��С�
    //ModifyStyle(0, WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
    ModifyStyle(0, WS_CLIPCHILDREN);

    mMenuMain.LoadMenu(IDR_MENU_MAIN);
    SetMenu(&mMenuMain);

    // IDM_ABOUTBOX ������ϵͳ���Χ�ڡ�
    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != NULL)
    {
        BOOL bNameValid;
        CString strAboutMenu;
        bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
        ASSERT(bNameValid);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    // ���ô˶Ի����ͼ�ꡣ  ��Ӧ�ó��������ڲ��ǶԻ���ʱ����ܽ��Զ�
    //  ִ�д˲���
    SetIcon(m_hIcon, TRUE);            // ���ô�ͼ��
    SetIcon(m_hIcon, FALSE);        // ����Сͼ��

    // TODO: �ڴ����Ӷ���ĳ�ʼ������
    CDC* pDC = mStreamMsg.GetDC();
    CSize size = pDC->GetTextExtent(_T(" "));
    mStreamMsg.ReleaseDC(pDC);
    CRect StreamMsgRect;
    mStreamMsg.GetWindowRect(StreamMsgRect);
    ScreenToClient(StreamMsgRect);
    StreamMsgRect.bottom = StreamMsgRect.top + mDeviceStatusDlg->GetStreamMsgLineNum() * size.cy;
    mStreamMsg.MoveWindow(StreamMsgRect);

    mBaseFont = mStreamMsg.GetFont();
    mBaseFontHeight = size.cy;

    CDC* dc = GetDC();
    mDlgBkColor = dc->GetBkColor();
    ReleaseDC(dc);

    OnInitFinish = true;

    int iWidth = GetSystemMetrics(SM_CXSCREEN);
    int iHeight = GetSystemMetrics(SM_CYSCREEN);
    mDlgMinWidth = min(mDlgMinWidth, iWidth);
    mDlgMinHeight = min(mDlgMinHeight, iHeight);

    MoveWindow((iWidth-mDlgMinWidth)/2, (iHeight-mDlgMinHeight)/2, mDlgMinWidth, mDlgMinHeight, TRUE);

    mTabMainStatus.InsertItem(0, _T("Device"));
    mDeviceListDlg.Create(IDD_DIALOG_DEVICELIST, &mTabMainStatus);


    mDeviceDisDlg.Create(IDD_DIALOG_DISPLAY, this);
    mDeviceDisDlg.ShowWindow(SW_SHOW);

    mTabMainStatus.InsertItem(1, _T("Control"));
    mEmptyDlg = new GenICamMenuDlg(this, NULL);
    mEmptyDlg->Create(IDD_DIALOG_GENICAM_MENU, this);
    mEmptyDlg->ShowWindow(SW_HIDE);
    mGenICamMenuDlg = mEmptyDlg;

    mTabMainStatus.InsertItem(2, _T("Status"));
    mDeviceStatusEmptyDlg = new DeviceStatusDlg(this, NULL);
    mDeviceStatusEmptyDlg->Create(IDD_DIALOG_STATUS, this);
    mDeviceStatusEmptyDlg->ShowWindow(SW_HIDE);
    mDeviceStatusDlg = mDeviceStatusEmptyDlg;

    mTabMainStatus.SetCurSel(TabDeviceList);

    DrawStatusTab();
    DrawDisplayDlg();

    OnTcnSelchangeTabMainStatus(NULL, NULL);

    mCardDlg = new CaptureCardCtrlDlg(this);
    mCardDlg->Create(IDD_DIALOG_CAPTURECARD_CONTROL, this);
    mCardDlg->ShowWindow(SW_HIDE);


    return TRUE;  // ���ǽ��������õ��ؼ������򷵻� TRUE
}

void COCTDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialog::OnSysCommand(nID, lParam);
    }
}

// �����Ի���������С����ť������Ҫ����Ĵ���
//  �����Ƹ�ͼ�ꡣ  ����ʹ���ĵ�/��ͼģ�͵� MFC Ӧ�ó���
//  �⽫�ɿ���Զ���ɡ�

void COCTDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this); // ���ڻ��Ƶ��豸������

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        // ʹͼ���ڹ����������о���
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // ����ͼ��
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialog::OnPaint();
    }

    ReDrawAll();
    mDisplayGroupBox.RedrawWindow();
    mTabMainStatus.RedrawWindow();
    DrawStatusTab();
    DrawDisplayDlg();
}
//���û��϶���С������ʱϵͳ���ô˺���ȡ�ù��
//��ʾ��
HCURSOR COCTDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void COCTDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialog::OnSize(nType, cx, cy);

    // TODO: �ڴ˴�������Ϣ�����������
    if (nType == SIZE_RESTORED || nType == SIZE_MAXIMIZED)//�����С�����䶯����������resize
    {
        if (!OnInitFinish)
            return;

        //DrawStatusTab();
        //DrawDisplayDlg();
        //UpdateWindow();
        Invalidate();
    }
}

void COCTDlg::OnGetMinMaxInfo(MINMAXINFO* lpMMI)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ
    lpMMI->ptMinTrackSize.x = mDlgMinWidth;
    lpMMI->ptMinTrackSize.y = mDlgMinHeight;

    CDialog::OnGetMinMaxInfo(lpMMI);
}




void COCTDlg::OnFileExit()
{
    // TODO: �ڴ�����������������
    CDialog::OnCancel();
}

HBRUSH COCTDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

    // TODO:  �ڴ˸��� DC ���κ�����
    if (pWnd->GetDlgCtrlID() == IDC_STATIC_MAIN_DIAPLAY)
    {
        hbr =(HBRUSH)CreateSolidBrush(RGB(255, 255, 255));//������ɫ
    }
    else if (pWnd->GetDlgCtrlID() == IDC_EDIT_MAIN_STREAMMSG)
    {
        DlgPicDisplayCtrl* Ctrl = mDeviceDisDlg.mCurSelWindow.DisCtrl;
        if (Ctrl && Ctrl->IsCapturing())
        {
            pDC->SetTextColor(RGB(255, 255, 255));
            pDC->SetBkColor(RGB(255, 0, 0));
        }
    }
    
    // TODO:  ���Ĭ�ϵĲ������軭�ʣ��򷵻���һ������
    return hbr;
}

void COCTDlg::OnMouseMove(UINT nFlags, CPoint point)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ

    if (mMouseDraging)
    {
        HCURSOR hCur = LoadCursor(NULL, IDC_SIZEWE);
        ::SetCursor(hCur);
        CRect ItemRect;
        mTabMainStatus.GetWindowRect(ItemRect);
        ScreenToClient(ItemRect);
        CRect DlgRect;
        GetClientRect(DlgRect);
        DlgRect.InflateRect(-150, 0, -150, 0);
        if (point.x < DlgRect.left)
            ItemRect.right = DlgRect.left;
        else if (point.x > DlgRect.right)
            ItemRect.right = DlgRect.right;
        else
            ItemRect.right = point.x;
        mTabDlgWidthPersent = 0.0;
        mTabMainStatusDlgWidth = ItemRect.Width();
        //SendMessage(WM_SIZE);
        //DrawStatusTab();
        //DrawDisplayDlg();
        //UpdateWindow();
        Invalidate();
    }
    else if (mMouseDraging || mMouseCheckRect.PtInRect(point))
    {
        HCURSOR hCur = LoadCursor(NULL, IDC_SIZEWE);
        ::SetCursor(hCur);
    }


    CDialog::OnMouseMove(nFlags, point);
}

void COCTDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ

    if (mMouseCheckRect.PtInRect(point))
    {
        HCURSOR hCur = LoadCursor(NULL, IDC_SIZEWE);
        ::SetCursor(hCur);
        mMouseDraging = true;
        SetCapture();
    }

    CDialog::OnLButtonDown(nFlags, point);
}


void COCTDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ
    mMouseDraging = false;
    ReleaseCapture();
    CDialog::OnLButtonUp(nFlags, point);
}

BOOL COCTDlg::OnEraseBkgnd(CDC* pDC)
{
    // TODO: �ڴ�������Ϣ������������/�����Ĭ��ֵ
    return TRUE;
    //return CDialog::OnEraseBkgnd(pDC);
}


void COCTDlg::OnTcnSelchangeTabMainStatus(NMHDR *pNMHDR, LRESULT *pResult)
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    if (pResult)
        *pResult = 0;
    int CurSel = mTabMainStatus.GetCurSel();
    if (TabDeviceList == CurSel)
    {
        mDeviceListDlg.ShowWindow(SW_SHOW);
        mDeviceListDlg.SetFocus();
        mGenICamMenuDlg->ShowWindow(SW_HIDE);
        mGenICamMenuDlg->SetGenICamPollingEnable(false);
        mDeviceStatusDlg->ShowWindow(SW_HIDE);
    }
    else if (TabGenICamControl == CurSel)
    {
        mDeviceListDlg.ShowWindow(SW_HIDE);
        mGenICamMenuDlg->ShowWindow(SW_SHOW);
        mGenICamMenuDlg->SetFocus();
        mGenICamMenuDlg->SetGenICamPollingEnable(true);
        mDeviceStatusDlg->ShowWindow(SW_HIDE);
    }
    else if (TabDeviceStatus == CurSel)
    {
        mDeviceListDlg.ShowWindow(SW_HIDE);
        mGenICamMenuDlg->ShowWindow(SW_HIDE);
        mGenICamMenuDlg->SetGenICamPollingEnable(false);
        mDeviceStatusDlg->ShowWindow(SW_SHOW);
        mDeviceStatusDlg->SetFocus();
    }
}


void COCTDlg::ReDrawAll()
{
    CDC *dc = GetDC();
    CRect DlgRect;
    GetClientRect(DlgRect);

    CBrush Brush(RGB(255, 255, 255));
    dc->SelectObject(Brush);
    CPen Pen(PS_SOLID, 1, RGB(255, 255, 255));
    dc->SelectObject(Pen);
    dc->Rectangle(DlgRect);
    Pen.DeleteObject();

    Pen.CreatePen(PS_SOLID, 2, mDlgBkColor-RGB(15,15,15));
    dc->SelectObject(Pen);
    DrawShortCutItem(dc, DlgRect.Width());
    Pen.DeleteObject();

    ReleaseDC(dc);
}

void COCTDlg::DrawShortCutItem(CDC* dc, LONG DlgWidth)
{
    dc->MoveTo(CPoint(0, mShortCutHeight));
    dc->LineTo(CPoint(DlgWidth, mShortCutHeight));
}

void COCTDlg::DrawStatusTab()
{
    CRect DlgRect;
    GetClientRect(DlgRect);
    CRect ItemRect = DlgRect;
    ItemRect.InflateRect(-mItemSpacing,-mItemSpacing,-mItemSpacing,-mItemSpacing);
    ItemRect.InflateRect(0, -mShortCutHeight, 0, 0);
    if (mTabDlgWidthPersent != 0.0)
        mTabMainStatusDlgWidth = (LONG)(mTabDlgWidthPersent*DlgRect.Width());
    //mTabMainStatusDlgWidth = min(mTabMainStatusDlgWidth, DlgRect.Width()-150);
    if (mTabMainStatusDlgWidth < 200)
        mTabMainStatusDlgWidth = 200;
    else if (mTabMainStatusDlgWidth > DlgRect.Width() - 150)
        mTabMainStatusDlgWidth = DlgRect.Width() - 150;
    ItemRect.right = ItemRect.left + mTabMainStatusDlgWidth;
    mTabMainStatus.MoveWindow(ItemRect);

    CRect ChildDlgRect = ItemRect;
    ChildDlgRect.InflateRect(0, 10, -11, -45);
    mDeviceListDlg.MoveWindow(ChildDlgRect);
    mDeviceListDlg.Invalidate();

    ChildDlgRect = ItemRect;
    ChildDlgRect.InflateRect(-5, -30, -5, -5);
    mGenICamMenuDlg->MoveWindow(ChildDlgRect);
    mGenICamMenuDlg->Invalidate();

    ChildDlgRect = ItemRect;
    ChildDlgRect.InflateRect(-5, -30, -5, -5);
    mDeviceStatusDlg->MoveWindow(ChildDlgRect);
    mDeviceStatusDlg->Invalidate();

    //OnTcnSelchangeTabMainStatus(NULL, NULL);

    mMouseCheckRect = ItemRect;
    mMouseCheckRect.left = ItemRect.right - 3;
    mMouseCheckRect.right = ItemRect.right + 3;
}

void COCTDlg::DrawDisplayDlg()
{
    CRect DlgRect;
    GetClientRect(DlgRect);
    CRect TabRect;
    mTabMainStatus.GetWindowRect(TabRect);
    ScreenToClient(TabRect);
    CRect StreamMsgRect;
    mStreamMsg.GetWindowRect(StreamMsgRect);
    ScreenToClient(StreamMsgRect);

    CRect DispalyItemRect;
    DispalyItemRect.left = TabRect.right + mItemSpacing;
    DispalyItemRect.top = TabRect.top;
    DispalyItemRect.right = DlgRect.right - mItemSpacing;
    DispalyItemRect.bottom = TabRect.bottom;

    mDisplayGroupBox.MoveWindow(DispalyItemRect);

    CRect DispalyDlgRect = DispalyItemRect;
    DispalyDlgRect.InflateRect(-mItemSpacing, -mItemSpacing - 20, -mItemSpacing, -2*mItemSpacing - StreamMsgRect.Height());
    mDeviceDisDlg.MoveWindow(DispalyDlgRect);
    mDeviceDisDlg.RedrawWindow();

    StreamMsgRect.left = DispalyDlgRect.left + mItemSpacing;
    StreamMsgRect.top = DispalyDlgRect.bottom;
    StreamMsgRect.right = DispalyDlgRect.right - mItemSpacing;
    StreamMsgRect.bottom = DispalyItemRect.bottom - 2*mItemSpacing;
    mStreamMsg.MoveWindow(StreamMsgRect);
}

void COCTDlg::SetControlDlg(GenICamMenuDlg * Dlg)
{
    if (mGenICamMenuDlg == Dlg)
        return;

    if (!IsWindow(this->m_hWnd))
        return;

    CRect ItemRect;
    mGenICamMenuDlg->GetWindowRect(ItemRect);
    ScreenToClient(ItemRect);
    mGenICamMenuDlg->SetGenICamPollingEnable(false);
    mGenICamMenuDlg->ShowWindow(SW_HIDE);

    if (!Dlg)
        mGenICamMenuDlg = mEmptyDlg;
    else
        mGenICamMenuDlg = Dlg;

    mGenICamMenuDlg->MoveWindow(ItemRect);
    mGenICamMenuDlg->ShowWindow(SW_HIDE);
    mGenICamMenuDlg->SetGenICamPollingEnable(true);
    OnTcnSelchangeTabMainStatus(NULL, NULL);
}

void COCTDlg::SetStatusDlg(DeviceStatusDlg * Dlg)
{
    if (mDeviceStatusDlg == Dlg)
        return;

    if (!IsWindow(this->m_hWnd))
        return;

    CRect ItemRect;
    mDeviceStatusDlg->GetWindowRect(ItemRect);
    ScreenToClient(ItemRect);
    mDeviceStatusDlg->ShowWindow(SW_HIDE);

    mStreamMsg.SetSel(0, 0);
    mStreamMsg.SetWindowText(_T(""));

    if (!Dlg)
        mDeviceStatusDlg = mDeviceStatusEmptyDlg;
    else
        mDeviceStatusDlg = Dlg;

    mDeviceStatusDlg->MoveWindow(ItemRect);

    mDeviceStatusDlg->ShowWindow(SW_HIDE);
    OnTcnSelchangeTabMainStatus(NULL, NULL);
}

void COCTDlg::OnCancel()
{
    // TODO: �ڴ�����ר�ô����/����û���

    if (mDebugDlg)
    {
        if (IsWindow(mDebugDlg->GetSafeHwnd()))
            mDebugDlg->OnCancel();

        SAFE_DELETE(mDebugDlg);
    }

    mDeviceDisDlg.CloseAllDevice();

    CDialog::OnCancel();
}




afx_msg LRESULT COCTDlg::OnStreammsgrefresh(WPARAM wParam, LPARAM lParam)
{
    CString Msg;

    if (!IsWindow(GetSafeHwnd()))
    {
        OutputDebugString(_T("[STATUS] OnStreammsgrefresh: window invalid\n"));
        return 0;
    }

    DlgPicDisplayCtrl* DisCtrl = mDeviceDisDlg.mCurSelWindow.DisCtrl;

    if (DisCtrl && DisCtrl->IsCapturing())
    {
        DisCtrl->GetCaptureMsg(Msg);
        OutputDebugString(_T("[STATUS] OnStreammsgrefresh: capturing mode, msg follows\n"));
    }
    else
    {
        mDeviceStatusDlg->GetStreamMessageString(Msg);
        OutputDebugString(_T("[STATUS] OnStreammsgrefresh: streaming mode\n"));
    }

    OutputDebugString(_T("[STATUS] OnStreammsgrefresh: setting text: ") + Msg + _T("\n"));

    mStreamMsg.SetRedraw(FALSE);//��ֹ��˸
    //mStreamMsg.SetSel(0, 0);
    mStreamMsg.SetWindowText(Msg);
    mStreamMsg.SetRedraw(TRUE);

    return 0;
}

afx_msg LRESULT COCTDlg::OnStopstreammsgrefresh(WPARAM wParam, LPARAM lParam)
{
    if (!IsWindow(GetSafeHwnd()))
        return 0;

    DlgPicDisplayCtrl* DisCtrl = mDeviceDisDlg.mCurSelWindow.DisCtrl;

    if (!DisCtrl)
        return 0;

    if (DisCtrl->IsCapturing())
        return 0;

    if (DisCtrl->IsCaptureCardDevice())
        return 0;

    CString Str = _T("");
    CString Temp;
    Temp.Format(_T("Stream: %llu frame  "), DisCtrl->mLastStreamState.FrameCounter);
    Str += Temp;

    Temp.Format(_T("%.02f FPS  "), DisCtrl->mLastStreamState.FrameRate);
    Str += Temp;

    Temp.Format(_T("%.02f Mbps\r\n"), DisCtrl->mLastStreamState.Bandwidth);
    Str += Temp;

    Temp.Format(_T("Error count: %llu  "), DisCtrl->mLastStreamState.ErrorFrameCounter);
    Str += Temp;

    Temp.Format(_T("Last Error Message: %s\r\n"), DisCtrl->mLastStreamState.LastErrorString.GetWchar());
    Str += Temp;

    Temp.Format(_T("Warning Message: %s\r\n"), DisCtrl->mLastStreamState.WarningString.GetWchar());
    Str += Temp;

    mDeviceStatusDlg->SetStreamMessageString(Str);

    mStreamMsg.SetRedraw(FALSE);//��ֹ��˸
                                //mStreamMsg.SetSel(0, 0);
    mStreamMsg.SetWindowText(Str);
    mStreamMsg.SetRedraw(TRUE);

    return 0;
}


void COCTDlg::OnEnSetfocusEditMainStreammsg()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    ::SendMessage(mStreamMsg.GetSafeHwnd(), WM_KILLFOCUS, NULL, NULL);
}




void COCTDlg::OnHelpAbout()
{
    // TODO: �ڴ�����������������
    CAboutDlg About;
    About.DoModal();
}


BOOL COCTDlg::PreTranslateMessage(MSG* pMsg)
{
    // TODO: �ڴ�����ר�ô����/����û���

    return __super::PreTranslateMessage(pMsg);
}


