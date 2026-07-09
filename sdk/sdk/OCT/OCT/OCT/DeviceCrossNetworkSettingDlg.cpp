// DeviceCrossNetworkSettingDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceCrossNetworkSettingDlg.h"
#include "afxdialogex.h"
#include "NetworkAddressDlg.h"

// DeviceCrossNetworkSettingDlg 对话框

IMPLEMENT_DYNAMIC(DeviceCrossNetworkSettingDlg, CDialog)

DeviceCrossNetworkSettingDlg::DeviceCrossNetworkSettingDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_CROSSNETWORKSETTING, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    std::vector<OcString>().swap(mIPList);
    //mIPList.push_back("169.254.100.100");
}

DeviceCrossNetworkSettingDlg::~DeviceCrossNetworkSettingDlg()
{
    std::vector<OcString>().swap(mIPList);
}

void DeviceCrossNetworkSettingDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_CROSSNETWORKSETTING, mCrossNetworkIPList);
}


BEGIN_MESSAGE_MAP(DeviceCrossNetworkSettingDlg, CDialog)
    ON_BN_CLICKED(IDC_BUTTON_CROSSNETWORK_ADD, &DeviceCrossNetworkSettingDlg::OnBnClickedButtonCrossnetworkAdd)
    ON_BN_CLICKED(IDC_BUTTON_CROSSNETWORK_Delete, &DeviceCrossNetworkSettingDlg::OnBnClickedButtonCrossnetworkDelete)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_CROSSNETWORKSETTING, &DeviceCrossNetworkSettingDlg::OnNMDblclkListCrossnetworksetting)
END_MESSAGE_MAP()


// DeviceCrossNetworkSettingDlg 消息处理程序


BOOL DeviceCrossNetworkSettingDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    CRect ListRect;
    mCrossNetworkIPList.GetClientRect(ListRect);

    mCrossNetworkIPList.DeleteAllItems();
    DWORD dwStyle = mCrossNetworkIPList.GetExtendedStyle();
    dwStyle |= LVS_EX_FULLROWSELECT; //整行选中，当鼠标点击某个单元式那一整行都选中。
    dwStyle |= LVS_EX_GRIDLINES; //添加网格线。
    mCrossNetworkIPList.SetExtendedStyle(dwStyle);
    mCrossNetworkIPList.InsertColumn(0, _T("Cross-network IP"), LVCFMT_CENTER, ListRect.Width());

    for (size_t i = 0; i < mIPList.size(); i++)
    {
        mCrossNetworkIPList.InsertItem((int)i, mIPList[i].GetWchar());
    }

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void DeviceCrossNetworkSettingDlg::OnBnClickedButtonCrossnetworkAdd()
{
    // TODO: 在此添加控件通知处理程序代码
    NetworkAddressDlg NetworkIP;
    if (IDOK != NetworkIP.DoModal())
        return;

    OcString IP = NetworkIP.mNetworkAddress;
    if (IP == "0.0.0.0")
    {
        CreateAttentionBox(_T("Invalid IP address!"));
        return;
    }

    mIPListMutex.lock();
    mCrossNetworkIPList.InsertItem((int)mIPList.size(), IP.GetWchar());
    mIPList.push_back(IP);
    mIPListMutex.unlock();
}


void DeviceCrossNetworkSettingDlg::OnBnClickedButtonCrossnetworkDelete()
{
    // TODO: 在此添加控件通知处理程序代码
    mIPListMutex.lock();
    POSITION Pos;
    int itmeID;
    while (Pos = mCrossNetworkIPList.GetFirstSelectedItemPosition())
    {
        itmeID = mCrossNetworkIPList.GetNextSelectedItem(Pos);
        mCrossNetworkIPList.DeleteItem(itmeID);
        auto item = mIPList.begin() + itmeID;
        item = mIPList.erase(item);
    }
    mIPListMutex.unlock();
}


void DeviceCrossNetworkSettingDlg::OnNMDblclkListCrossnetworksetting(NMHDR *pNMHDR, LRESULT *pResult)
{
    LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    // TODO: 在此添加控件通知处理程序代码
    *pResult = 0;

    POSITION Pos = mCrossNetworkIPList.GetFirstSelectedItemPosition();
    int itmeID = mCrossNetworkIPList.GetNextSelectedItem(Pos);

    if (itmeID < 0)
        return;

    NetworkAddressDlg NetworkIP;
    NetworkIP.mNetworkAddress = mIPList[itmeID].GetWchar();
    if (IDOK != NetworkIP.DoModal())
        return;

    OcString IP = NetworkIP.mNetworkAddress;
    if (IP == "0.0.0.0")
    {
        CreateAttentionBox(_T("Invalid IP address!"));
        return;
    }

    mCrossNetworkIPList.DeleteItem(itmeID);

    mCrossNetworkIPList.InsertItem(itmeID, IP.GetWchar());
    mIPList[itmeID] = IP;
}

void DeviceCrossNetworkSettingDlg::GetCrossNetworkIPList(std::vector<OcString>& IPList)
{
    mIPListMutex.lock();
    std::vector<OcString>().swap(IPList);
    IPList.assign(mIPList.begin(), mIPList.end());
    mIPListMutex.unlock();
}
