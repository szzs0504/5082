// ProgressDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "ProgressDlg.h"
#include "afxdialogex.h"


// ProgressDlg 对话框

IMPLEMENT_DYNAMIC(ProgressDlg, CDialog)

ProgressDlg::ProgressDlg(CString Title, uint32_t MaxCount, CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_PROGRESS, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mCloseEnable = false;
    mTitle = Title;
    mMaxCount = MaxCount;
}

ProgressDlg::~ProgressDlg()
{
}

void ProgressDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_PROGRESS_PUBLIC, mProgress);
    DDX_Control(pDX, IDC_STATIC_PROGRESS_STATIC, mProgressCounter);
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(ProgressDlg, CDialog)
    ON_WM_CLOSE()
END_MESSAGE_MAP()


// ProgressDlg 消息处理程序


BOOL ProgressDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    SetWindowText(mTitle);
    mProgress.SetRange(0, mMaxCount);
    mProgress.SetPos(0);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void ProgressDlg::OnClose()
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    if (!mCloseEnable)
        return;

    CDialog::OnClose();
}

void ProgressDlg::SetCurPos(uint32_t Pos)
{
    mProgress.SetPos(Pos);
    CString CounterTxt;
    CounterTxt.Format(_T("%d/%d"), Pos, mMaxCount);
    mProgressCounter.SetWindowText(CounterTxt);

}

void ProgressDlg::CloseDlg()
{
    mCloseEnable = true;
    DestroyWindow();
}


