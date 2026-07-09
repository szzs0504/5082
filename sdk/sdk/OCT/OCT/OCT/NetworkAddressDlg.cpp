// NetworkAddressDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "NetworkAddressDlg.h"
#include "afxdialogex.h"


// NetworkAddressDlg 对话框

IMPLEMENT_DYNAMIC(NetworkAddressDlg, CDialog)

NetworkAddressDlg::NetworkAddressDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_NETWORKADDR, pParent)
{
    mNetworkAddress = "0.0.0.0";
}

NetworkAddressDlg::NetworkAddressDlg(CString NetworkAddress, CWnd * pParent)
{
    mNetworkAddress = NetworkAddress;
}

NetworkAddressDlg::~NetworkAddressDlg()
{
}

void NetworkAddressDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(NetworkAddressDlg, CDialog)
    ON_BN_CLICKED(IDOK, &NetworkAddressDlg::OnBnClickedOk)
END_MESSAGE_MAP()


// NetworkAddressDlg 消息处理程序


void NetworkAddressDlg::OnBnClickedOk()
{
    // TODO: 在此添加控件通知处理程序代码
    GetDlgItemText(IDC_IPADDRESS_NETWORKADDR, mNetworkAddress);
    CDialog::OnOK();
}


BOOL NetworkAddressDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化

    SetDlgItemText(IDC_IPADDRESS_NETWORKADDR, mNetworkAddress);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}
