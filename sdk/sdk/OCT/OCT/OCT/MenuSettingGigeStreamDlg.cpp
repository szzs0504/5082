// MenuSettingGigeStreamDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "MenuSettingGigeStreamDlg.h"
#include "afxdialogex.h"


// MenuSettingGigeStreamDlg 对话框

IMPLEMENT_DYNAMIC(MenuSettingGigeStreamDlg, CDialog)

MenuSettingGigeStreamDlg::MenuSettingGigeStreamDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_SETTING_GIGESTREAM, pParent)
    , AttentionBox(this)
{
    mStreamParam.PacketResendEnable = true;
    mStreamParam.PacketResendTimeout = 1000;
    mStreamParam.RetrieveBufferMode = 0;
    mStreamParam.StreamPacketSetEnable = false;
    mStreamParam.StreamPacketSize = 1500;
}

MenuSettingGigeStreamDlg::~MenuSettingGigeStreamDlg()
{
}

void MenuSettingGigeStreamDlg::Set()
{
    mStreamParam.PacketResendEnable = mPacketResendEnableItem.GetCurSel() ? true : false;
    mStreamParam.PacketResendTimeout = GetDlgItemInt(IDC_EDIT_SET_PACKETRESENDTIMEOUT);
    mStreamParam.RetrieveBufferMode = mRetrieveBufferMode.GetCurSel();
    mStreamParam.StreamPacketSetEnable = (mStreamPacketSetEnableItem.GetCheck() != 0);
    mStreamParam.StreamPacketSize = GetDlgItemInt(IDC_EDIT_SET_STREAMPACKETSIZE);
}

void MenuSettingGigeStreamDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_SET_PACKETRESENDENABLE, mPacketResendEnableItem);
    DDX_Control(pDX, IDC_EDIT_SET_PACKETRESENDTIMEOUT, mPacketResendTimeoutItem);
    DDX_Control(pDX, IDC_CHECK_SET_STREAMPACKETSIZE, mStreamPacketSetEnableItem);
    DDX_Control(pDX, IDC_EDIT_SET_STREAMPACKETSIZE, mStreamPacketSizeItem);
    DDX_Control(pDX, IDC_STATIC_SET_STREAMPACKETSIZE, mStaticStreamPacketSize);
    DDX_Control(pDX, IDC_COMBO_SET_RETRIEVEBUFMODE, mRetrieveBufferMode);

}


BEGIN_MESSAGE_MAP(MenuSettingGigeStreamDlg, CDialog)
    ON_CBN_SELCHANGE(IDC_COMBO_SET_PACKETRESENDENABLE, &MenuSettingGigeStreamDlg::OnCbnSelchangeComboSetPacketresendenable)
    ON_WM_PAINT()
    ON_BN_CLICKED(IDC_CHECK_SET_STREAMPACKETSIZE, &MenuSettingGigeStreamDlg::OnBnClickedCheckSetStreampacketsize)
    ON_EN_KILLFOCUS(IDC_EDIT_SET_STREAMPACKETSIZE, &MenuSettingGigeStreamDlg::OnEnKillfocusEditSetStreampacketsize)
    ON_EN_CHANGE(IDC_EDIT_SET_STREAMPACKETSIZE, &MenuSettingGigeStreamDlg::OnEnChangeEditSetStreampacketsize)
    ON_CBN_SELCHANGE(IDC_COMBO_SET_RETRIEVEBUFMODE, &MenuSettingGigeStreamDlg::OnCbnSelchangeComboSetRetrievebufmode)
END_MESSAGE_MAP()


// MenuSettingGigeStreamDlg 消息处理程序


void MenuSettingGigeStreamDlg::OnCbnSelchangeComboSetPacketresendenable()
{
    // TODO: 在此添加控件通知处理程序代码
}

BOOL MenuSettingGigeStreamDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化

    mPacketResendEnableItem.ResetContent();
    mPacketResendEnableItem.InsertString(0, _T("FALSE"));
    mPacketResendEnableItem.InsertString(1, _T("TRUE"));
    mPacketResendEnableItem.SetCurSel(mStreamParam.PacketResendEnable ? 1 : 0);

    CString Temp;
    Temp.Format(_T("%d"), mStreamParam.PacketResendTimeout);
    mPacketResendTimeoutItem.SetWindowText(Temp);

    mRetrieveBufferMode.ResetContent();
    mRetrieveBufferMode.InsertString(0, _T("Sequential"));
    mRetrieveBufferMode.InsertString(1, _T("Latest"));
    mRetrieveBufferMode.InsertString(2, _T("Delete Cache"));
    mRetrieveBufferMode.SetCurSel(mStreamParam.RetrieveBufferMode);

    mStreamPacketSetEnableItem.SetCheck(mStreamParam.StreamPacketSetEnable);

    mPacketSizeTime = (int32_t)mStreamParam.StreamPacketSize;
    if (mPacketSizeTime < 0)
        mPacketSizeTime = 0;

    Temp.Format(_T("%d"), mPacketSizeTime);
    mStreamPacketSizeItem.SetWindowText(Temp);
    mStreamPacketSizeItem.EnableWindow(mStreamParam.StreamPacketSetEnable);

    Temp.Format(_T(""));
    mStaticStreamPacketSize.SetWindowTextW(Temp);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void MenuSettingGigeStreamDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()

}


void MenuSettingGigeStreamDlg::OnBnClickedCheckSetStreampacketsize()
{
    // TODO: 在此添加控件通知处理程序代码
    mStreamParam.StreamPacketSetEnable = !mStreamParam.StreamPacketSetEnable;
    mStreamPacketSetEnableItem.SetCheck(mStreamParam.StreamPacketSetEnable);
    mStreamPacketSizeItem.EnableWindow(mStreamParam.StreamPacketSetEnable);
}




void MenuSettingGigeStreamDlg::OnEnKillfocusEditSetStreampacketsize()
{
    // TODO: 在此添加控件通知处理程序代码
    //UINT Data = GetDlgItemInt(IDC_EDIT_SET_STREAMPACKETSIZE);

    //if (Data < 0 || Data >= 80)
    //{
    //    CreateAttentionBox(_T("Out of range. Min = 0, Max = 80."));
    //    SetDlgItemInt(IDC_EDIT_SET_STREAMPACKETSIZE, mPacketSizeTime);
    //    mStreamPacketSizeItem.SetFocus();
    //}
}


void MenuSettingGigeStreamDlg::OnEnChangeEditSetStreampacketsize()
{
    // TODO:  如果该控件是 RICHEDIT 控件，它将不
    // 发送此通知，除非重写 __super::OnInitDialog()
    // 函数并调用 CRichEditCtrl().SetEventMask()，
    // 同时将 ENM_CHANGE 标志“或”运算到掩码中。

    // TODO:  在此添加控件通知处理程序代码
    //UINT Data = GetDlgItemInt(IDC_EDIT_SET_STREAMPACKETSIZE);

    //CString Temp;
    //Temp.Format(_T("*128 + 28 + 8 = %d"), Data * 128 + 28 + 8);
    //mStaticStreamPacketSize.SetWindowTextW(Temp);

}


void MenuSettingGigeStreamDlg::OnCbnSelchangeComboSetRetrievebufmode()
{
    // TODO: 在此添加控件通知处理程序代码
}
