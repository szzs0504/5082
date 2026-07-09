// AttentionDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "AttentionDlg.h"
#include "afxdialogex.h"

// AttentionDlg 对话框

IMPLEMENT_DYNAMIC(AttentionDlg, CDialog)




//AttentionDlg::AttentionDlg(CWnd* pParent /*=NULL*/)
//    : CDialog(IDD_DIALOG_ATTENTION, pParent)
//{
//}

AttentionDlg::AttentionDlg(CWnd* pParent, CString Message, CString Title, uint32_t Flag)
    : CDialog(IDD_DIALOG_ATTENTION, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mMessage = Message;
    mTitle = Title;
    mFlag = Flag;
}

AttentionDlg::~AttentionDlg()
{
}

void AttentionDlg::RefreshIcon()
{
    uint32_t IconID = mFlag & 0xf0;

    LPWSTR Icon;
    if (MB_ICONHAND == IconID)
        Icon = IDI_HAND;
    else if (MB_ICONQUESTION == IconID)
        Icon = IDI_QUESTION;
    else if (MB_ICONEXCLAMATION == IconID)
        Icon = IDI_EXCLAMATION;
    else if (MB_ICONASTERISK == IconID)
        Icon = IDI_ASTERISK;
    else if (MB_ICONWARNING == IconID)
        Icon = IDI_WARNING;
    else if (MB_ICONINFORMATION == IconID)
        Icon = IDI_INFORMATION;
    else
        Icon = IDI_ERROR;

    HICON hIcon;
    hIcon = LoadIcon(NULL, Icon);
    mPicIcon.SetIcon(hIcon);
}

void AttentionDlg::RefreshSize()
{
    CRect DlgRect;
    GetWindowRect(DlgRect);

    CRect EditRect;
    mAttentionMsg.GetWindowRect(EditRect);
    ScreenToClient(EditRect);

    CDC* dc = mAttentionMsg.GetDC();
    CSize TxtSize = dc->GetTextExtent(mMessage);
    mAttentionMsg.ReleaseDC(dc);

    LONG Width = TxtSize.cx;
    if (Width > 400)
        Width = 400;
    else if (Width < 200)
        Width = 200;
    LONG xDiff = Width - EditRect.Width();

    DlgRect.InflateRect(0, 0, xDiff, 0);
    MoveWindow(DlgRect);

    EditRect.InflateRect(0, 0, xDiff, 0);
    mAttentionMsg.MoveWindow(EditRect);

    mAttentionMsg.SetWindowText(mMessage);

    LONG Height = TxtSize.cy*mAttentionMsg.GetLineCount();
    if (Height > EditRect.Height())
        Height = EditRect.Height();

    EditRect.InflateRect(0, -(EditRect.Height() - Height) / 2, 0, -(EditRect.Height() - Height) / 2);
    mAttentionMsg.MoveWindow(EditRect);

    CRect ButtonRect;
    mOKButton.GetWindowRect(ButtonRect);
    ScreenToClient(ButtonRect);
    ButtonRect.OffsetRect(xDiff, -(EditRect.Height() - Height) / 2);
    mOKButton.MoveWindow(ButtonRect);

    CRect IconRect;
    CPoint Center = EditRect.CenterPoint();
    mPicIcon.GetWindowRect(IconRect);
    ScreenToClient(IconRect);
    IconRect = CRect(IconRect.left, Center.y - IconRect.Height() / 2, IconRect.right, Center.y + IconRect.Height() / 2);
    mPicIcon.MoveWindow(IconRect);
}

void AttentionDlg::RefreshPos()
{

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

}



void AttentionDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_ATTENTION, mAttentionMsg);
    DDX_Control(pDX, IDC_STATIC_ATTENTIONICON, mPicIcon);
    DDX_Control(pDX, IDOK, mOKButton);
}


BEGIN_MESSAGE_MAP(AttentionDlg, CDialog)
    ON_EN_SETFOCUS(IDC_EDIT_ATTENTION, &AttentionDlg::OnEnSetfocusEditAttention)
END_MESSAGE_MAP()


// AttentionDlg 消息处理程序


BOOL AttentionDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    SetWindowText(mTitle);

    //CFont* ptf = mAttentionMsg.GetFont();
    //LOGFONT lf;
    //ptf->GetLogFont(&lf);
    //lf.lfHeight = 18;
    //mEditFont.CreateFontIndirect(&lf);
    //mAttentionMsg.SetFont(&mEditFont);

    RefreshIcon();

    RefreshSize();

    RefreshPos();

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void AttentionDlg::OnEnSetfocusEditAttention()
{
    // TODO: 在此添加控件通知处理程序代码
    ::SendMessage(mAttentionMsg.GetSafeHwnd(), WM_KILLFOCUS, NULL, NULL);
}

AttentionBox::AttentionBox(CWnd* pParent)
{
    mParent = pParent;
    std::vector<AttentionCtrl>().swap(mDlgList);
}

AttentionBox::~AttentionBox()
{
    CloseAllAttentiongDlg();
}

INT_PTR AttentionBox::CreateAttentionBox(CString Message, CString Title, uint32_t Flag, bool DoModal)
{
    if (DoModal)
        return DoModalCreateBox(Message, Title, Flag);
    else
        return NormalCreateBox(Message, Title, Flag);

}

void AttentionBox::CloseAllAttentiongDlg()
{
    mMutex.lock();

    for (size_t i = 0; i < mDlgList.size(); i++)
    {
        if (IsWindow(mDlgList[i].Dlg->GetSafeHwnd()))
        {
            if (mDlgList[i].DoModal)
                mDlgList[i].Dlg->EndDialog(IDNO);
            else
                mDlgList[i].Dlg->DestroyWindow();
        }

        if (!mDlgList[i].DoModal)
        {
            SAFE_DELETE(mDlgList[i].Dlg);
        }
    }
    std::vector<AttentionCtrl>().swap(mDlgList);

    mMutex.unlock();
}

INT_PTR AttentionBox::DoModalCreateBox(CString Message, CString Title, uint32_t Flag)
{
    AttentionDlg NewDlg(mParent, Message, Title, Flag);

    AttentionCtrl DlgCtrl;
    DlgCtrl.DoModal = true;
    DlgCtrl.Dlg = &NewDlg;

    mMutex.lock();
    mDlgList.push_back(DlgCtrl);
    mMutex.unlock();

    return NewDlg.DoModal();
}

INT_PTR AttentionBox::NormalCreateBox(CString Message, CString Title, uint32_t Flag)
{
    AttentionDlg* NewDlg = new AttentionDlg(mParent, Message, Title, Flag);
    NewDlg->Create(IDD_DIALOG_ATTENTION, CWnd::FromHandle(GetDesktopWindow()));

    AttentionCtrl DlgCtrl;
    DlgCtrl.DoModal = false;
    DlgCtrl.Dlg = NewDlg;

    mMutex.lock();
    mDlgList.push_back(DlgCtrl);
    mMutex.unlock();

    NewDlg->ShowWindow(SW_SHOWNORMAL);
    NewDlg->SetFocus();

    return IDOK;
}



