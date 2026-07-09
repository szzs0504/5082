// MenuSettingU3vStreamDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "MenuSettingU3vStreamDlg.h"
#include "afxdialogex.h"


// MenuSettingU3vStreamDlg 对话框

IMPLEMENT_DYNAMIC(MenuSettingU3vStreamDlg, CDialogEx)

MenuSettingU3vStreamDlg::MenuSettingU3vStreamDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(IDD_DIALOG_SETTING_U3VSTREAM, pParent)
{

}

MenuSettingU3vStreamDlg::~MenuSettingU3vStreamDlg()
{
}

void MenuSettingU3vStreamDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_SET_RETRIEVEBUFMODE, mRetrieveBufferMode);
}


BEGIN_MESSAGE_MAP(MenuSettingU3vStreamDlg, CDialogEx)
    ON_CBN_SELCHANGE(IDC_COMBO_SET_RETRIEVEBUFMODE, &MenuSettingU3vStreamDlg::OnCbnSelchangeComboSetRetrievebufmode)
END_MESSAGE_MAP()


// MenuSettingU3vStreamDlg 消息处理程序


void MenuSettingU3vStreamDlg::Set()
{
}

void MenuSettingU3vStreamDlg::OnCbnSelchangeComboSetRetrievebufmode()
{
    // TODO: 在此添加控件通知处理程序代码
    mStreamParam.RetrieveBufferMode = mRetrieveBufferMode.GetCurSel();
}


BOOL MenuSettingU3vStreamDlg::OnInitDialog()
{
    __super::OnInitDialog();

    // TODO:  在此添加额外的初始化

    mRetrieveBufferMode.ResetContent();
    mRetrieveBufferMode.InsertString(0, _T("Sequential"));
    mRetrieveBufferMode.InsertString(1, _T("Latest"));
    mRetrieveBufferMode.InsertString(2, _T("Delete Cache"));
    mRetrieveBufferMode.SetCurSel(mStreamParam.RetrieveBufferMode);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}
