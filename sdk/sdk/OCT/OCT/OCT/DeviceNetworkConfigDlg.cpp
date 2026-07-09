// DeviceNetworkConfigDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceNetworkConfigDlg.h"
#include "afxdialogex.h"


// DeviceNetworkConfigDlg 对话框

IMPLEMENT_DYNAMIC(DeviceNetworkConfigDlg, CDialog)

DeviceNetworkConfigDlg::DeviceNetworkConfigDlg(CWnd* pParent /*=NULL*/, OcGigeDevice* Device)
    : CDialog(IDD_DIALOG_CONFIGUR_NETWORK, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mDevice = Device;
    mInterface = NULL;
    mDevice->RegisterCallBack(this, OcDeviceEvent::ConnectEvent);
}

DeviceNetworkConfigDlg::~DeviceNetworkConfigDlg()
{
    if (mDevice)
        mDevice->UnregisterCallBack(this, OcDeviceEvent::ConnectEvent);

    SAFE_DELETE(mInterface);
}

void DeviceNetworkConfigDlg::OnDeviceEvent(OcDevice * Device, OcDeviceEvent * Event)
{
    if (OcDeviceEvent::ConnectEvent == Event->GetEventType())
    {
        OcDeviceConnectEvent* CntEvent = dynamic_cast<OcDeviceConnectEvent*>(Event);
        if (OcDeviceConnectEvent::DisConnectEvent == CntEvent->GetConnectEventType())
        {
            CloseAllAttentiongDlg();

            if (IsWindow(GetSafeHwnd()))
                SendMessage(WM_CLOSE);

            mDevice->UnregisterCallBack(this, OcDeviceEvent::ConnectEvent);
            mDevice = NULL;
        }
    }
}

void DeviceNetworkConfigDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DeviceNetworkConfigDlg, CDialog)
    ON_WM_PAINT()
    ON_BN_CLICKED(IDOK2, &DeviceNetworkConfigDlg::OnBnClickedOk2)
    ON_BN_CLICKED(IDC_CHECK_NETCONFIG_PERSISTENTIP, &DeviceNetworkConfigDlg::OnBnClickedCheckNetconfigPersistentip)
    ON_WM_CLOSE()
    ON_BN_CLICKED(IDCANCEL2, &DeviceNetworkConfigDlg::OnBnClickedCancel2)
END_MESSAGE_MAP()


// DeviceNetworkConfigDlg 消息处理程序


void DeviceNetworkConfigDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()

    if (!mInterface)
        return;

    ((CButton*)GetDlgItem(IDC_CHECK_NETCONFIG_DHCP))->SetCheck(mDHCPConfigurationEnable);
    ((CButton*)GetDlgItem(IDC_CHECK_NETCONFIG_PERSISTENTIP))->SetCheck(mPersistentIPConfigurationEnable);

    GetDlgItem(IDC_PERSISTENT_IP)->EnableWindow(mPersistentIPConfigurationEnable);
    GetDlgItem(IDC_PERSISTENT_SUBNET_MARK)->EnableWindow(mPersistentIPConfigurationEnable);
    GetDlgItem(IDC_PERSISTENT_DEFAULT_GATEWAY)->EnableWindow(mPersistentIPConfigurationEnable);

}


BOOL DeviceNetworkConfigDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    mInterface = mDevice->GetDeviceNetworkInterfaceConfig();
    if (!mInterface)
    {
        CreateAttentionBox(_T("Get device currect network configuration error."));
        PostMessage(WM_CLOSE);
        return FALSE;
    }

    mDHCPCapabilityEnable = mInterface->IsCapabilityEnable(OcGigeNetworkInterfaceConfig::DHCP);
    mPersistentIPCapabilityEnable = mInterface->IsCapabilityEnable(OcGigeNetworkInterfaceConfig::PersistentIP);

    mDHCPConfigurationEnable = mInterface->IsConfigurationEnable(OcGigeNetworkInterfaceConfig::DHCP);
    mPersistentIPConfigurationEnable = mInterface->IsConfigurationEnable(OcGigeNetworkInterfaceConfig::PersistentIP);

    GetDlgItem(IDC_CHECK_NETCONFIG_LLA)->EnableWindow(0);
    GetDlgItem(IDC_CHECK_NETCONFIG_DHCP)->EnableWindow(mDHCPCapabilityEnable);
    GetDlgItem(IDC_CHECK_NETCONFIG_PERSISTENTIP)->EnableWindow(mPersistentIPCapabilityEnable);

    ((CButton*)GetDlgItem(IDC_CHECK_NETCONFIG_LLA))->SetCheck(1);

    OcGigeDeviceInfo::NetworkConfig CurIP;
    OcResult Result = mInterface->GetCurrectIP(CurIP);
    if (Result.IsFail())
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar());
        PostMessage(WM_CLOSE);
        return FALSE;
    }

    SetDlgItemText(IDC_EDIT_LOCALIP_ADDR, CurIP.IP);
    SetDlgItemText(IDC_EDIT_LOCALSUBNET_MARK, CurIP.SubnetMask);
    SetDlgItemText(IDC_EDIT_LOCALDEFAULT_GATEWAY, CurIP.Gateway);

    OcGigeDeviceInfo::NetworkConfig PersistentIP;
    Result = mInterface->GetPersistentIP(PersistentIP);
    if (Result.IsFail())
        return TRUE;

    GetDlgItem(IDC_PERSISTENT_IP)->SetWindowText(PersistentIP.IP);
    GetDlgItem(IDC_PERSISTENT_SUBNET_MARK)->SetWindowText(PersistentIP.SubnetMask);
    GetDlgItem(IDC_PERSISTENT_DEFAULT_GATEWAY)->SetWindowText(PersistentIP.Gateway);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void DeviceNetworkConfigDlg::OnBnClickedOk2()
{
    // TODO: 在此添加控件通知处理程序代码
    mDHCPConfigurationEnable = (((CButton*)GetDlgItem(IDC_CHECK_NETCONFIG_DHCP))->GetCheck() != 0);
    mPersistentIPConfigurationEnable = (((CButton*)GetDlgItem(IDC_CHECK_NETCONFIG_PERSISTENTIP))->GetCheck() != 0);

    OcResult Result;
    if (mPersistentIPConfigurationEnable)
    {
        OcGigeDeviceInfo::NetworkConfig PersistentIP;
        wchar_t Addr[64] = { 0 };
        GetDlgItemText(IDC_PERSISTENT_IP, Addr, 64);
        PersistentIP.IP = Addr;
        GetDlgItemText(IDC_PERSISTENT_SUBNET_MARK, Addr, 64);
        PersistentIP.SubnetMask = Addr;
        GetDlgItemText(IDC_PERSISTENT_DEFAULT_GATEWAY, Addr, 64);
        PersistentIP.Gateway = Addr;

        Result = mInterface->SetPersistentIP(PersistentIP);
        if (Result.IsFail())
        {
            CreateAttentionBox(Result.GetDetailDescription().GetWchar());
            return;
        }
    }

    uint32_t Type = 0;

    if (mDHCPConfigurationEnable)
        Type |= OcGigeNetworkInterfaceConfig::DHCP;

    if (mPersistentIPConfigurationEnable)
        Type |= OcGigeNetworkInterfaceConfig::PersistentIP;

    Result = mInterface->SetConfigurationEnable((OcGigeNetworkInterfaceConfig::LinkType)Type);
    if (Result.IsFail())
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar());
        return;
    }

    CDialog::OnOK();
}

void DeviceNetworkConfigDlg::OnBnClickedCheckNetconfigPersistentip()
{
    // TODO: 在此添加控件通知处理程序代码
    mPersistentIPConfigurationEnable = (((CButton*)GetDlgItem(IDC_CHECK_NETCONFIG_PERSISTENTIP))->GetCheck() != 0);
    Invalidate();
}


void DeviceNetworkConfigDlg::OnClose()
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    SAFE_DELETE(mInterface);
    __super::OnClose();
}


void DeviceNetworkConfigDlg::OnBnClickedCancel2()
{
    // TODO: 在此添加控件通知处理程序代码
    CDialog::OnCancel();
}
