// MenuSettingCommDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "MenuSettingCommDlg.h"
#include "afxdialogex.h"


// MenuSettingCommDlg 对话框

IMPLEMENT_DYNAMIC(MenuSettingCommDlg, CDialog)

MenuSettingCommDlg::MenuSettingCommDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_SETTING_COMM, pParent)
    , AttentionBox(this)
{
    mCommParam.HeartbeatEnable = true;
    mCommParam.HeartbeatTimeOut = 3000;
    mCommParam.CmdRetryCnt = 1;
    mCommParam.StreamBufferCnt = 32;
}

MenuSettingCommDlg::~MenuSettingCommDlg()
{
}

void MenuSettingCommDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_SETCOMM_HEARTENABLE, mHeartbeatEnableItem);
    DDX_Control(pDX, IDC_EDIT_SETCOMM_HEARTTIMEOUT, mHeartbeatTimeOutItem);
    DDX_Control(pDX, IDC_EDIT_SETCOMM_CMDRETRYCNT, mCmdRetryCntItem);
    DDX_Control(pDX, IDC_EDIT_SET_STREAMBUFFERCNT, mStreamBufferCntItem);
}


BEGIN_MESSAGE_MAP(MenuSettingCommDlg, CDialog)
    ON_WM_PAINT()
    ON_CBN_SELCHANGE(IDC_COMBO_SETCOMM_HEARTENABLE, &MenuSettingCommDlg::OnCbnSelchangeComboSetcommHeartenable)
    ON_EN_KILLFOCUS(IDC_EDIT_SETCOMM_HEARTTIMEOUT, &MenuSettingCommDlg::OnEnKillfocusEditSetcommHearttimeout)
    ON_EN_KILLFOCUS(IDC_EDIT_SETCOMM_CMDRETRYCNT, &MenuSettingCommDlg::OnEnKillfocusEditSetcommCmdretrycnt)
    ON_EN_KILLFOCUS(IDC_EDIT_SET_STREAMBUFFERCNT, &MenuSettingCommDlg::OnEnKillfocusEditSetStreambuffercnt)
END_MESSAGE_MAP()


// MenuSettingCommDlg 消息处理程序


void MenuSettingCommDlg::Set()
{
    mCommParam.HeartbeatEnable = mHeartbeatEnableItem.GetCurSel() ? true : false;
    mCommParam.HeartbeatTimeOut = GetDlgItemInt(IDC_EDIT_SETCOMM_HEARTTIMEOUT);
    mCommParam.CmdRetryCnt = GetDlgItemInt(IDC_EDIT_SETCOMM_CMDRETRYCNT);
    mCommParam.StreamBufferCnt = GetDlgItemInt(IDC_EDIT_SET_STREAMBUFFERCNT);
}

void MenuSettingCommDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()

}


void MenuSettingCommDlg::OnCbnSelchangeComboSetcommHeartenable()
{
    // TODO: 在此添加控件通知处理程序代码
    bool HeartbeatEnable = mHeartbeatEnableItem.GetCurSel()? true : false;
    mHeartbeatTimeOutItem.EnableWindow(HeartbeatEnable);
}


BOOL MenuSettingCommDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化

    mHeartbeatEnableItem.ResetContent();
    mHeartbeatEnableItem.InsertString(0, _T("FALSE"));
    mHeartbeatEnableItem.InsertString(1, _T("TRUE"));
    mHeartbeatEnableItem.SetCurSel(mCommParam.HeartbeatEnable ? 1 : 0);

    CString Temp;
    Temp.Format(_T("%d"), mCommParam.HeartbeatTimeOut);
    mHeartbeatTimeOutItem.SetWindowText(Temp);
    mHeartbeatTimeOutItem.EnableWindow(mCommParam.HeartbeatEnable);

    Temp.Format(_T("%d"), mCommParam.CmdRetryCnt);
    mCmdRetryCntItem.SetWindowText(Temp);

    Temp.Format(_T("%d"), mCommParam.StreamBufferCnt);
    mStreamBufferCntItem.SetWindowText(Temp);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void MenuSettingCommDlg::OnEnKillfocusEditSetcommHearttimeout()
{
    // TODO: 在此添加控件通知处理程序代码
    UINT Data = GetDlgItemInt(IDC_EDIT_SETCOMM_HEARTTIMEOUT);

    if (Data < 500 || Data > 10000)
    {
        CreateAttentionBox(_T("Out of range. Min = 500, Max = 10000."));
        SetDlgItemInt(IDC_EDIT_SETCOMM_HEARTTIMEOUT, mCommParam.HeartbeatTimeOut);
        mHeartbeatTimeOutItem.SetFocus();
    }
}


void MenuSettingCommDlg::OnEnKillfocusEditSetcommCmdretrycnt()
{
    // TODO: 在此添加控件通知处理程序代码
    UINT Data = GetDlgItemInt(IDC_EDIT_SETCOMM_CMDRETRYCNT);

    if (Data > 10)
    {
        CreateAttentionBox(_T("Out of range. Min = 0, Max = 10."));
        SetDlgItemInt(IDC_EDIT_SETCOMM_CMDRETRYCNT, mCommParam.CmdRetryCnt);
        mCmdRetryCntItem.SetFocus();
    }
}


void MenuSettingCommDlg::OnEnKillfocusEditSetStreambuffercnt()
{
    // TODO: 在此添加控件通知处理程序代码
    UINT Data = GetDlgItemInt(IDC_EDIT_SET_STREAMBUFFERCNT);

    if (Data < 10 || Data > 10000)
    {
        CreateAttentionBox(_T("Out of range. Min = 10, Max = 10000."));
        SetDlgItemInt(IDC_EDIT_SET_STREAMBUFFERCNT, mCommParam.StreamBufferCnt);
        mStreamBufferCntItem.SetFocus();
    }
}
