#pragma once
#include "OcGigeDevice.h"


// DeviceNetworkConfigDlg 对话框

class DeviceNetworkConfigDlg : public CDialog, AttentionBox, OcDeviceEvent
{
    DECLARE_DYNAMIC(DeviceNetworkConfigDlg)

public:
    DeviceNetworkConfigDlg(CWnd* pParent /*= NULL*/, OcGigeDevice* Device);   // 标准构造函数
    virtual ~DeviceNetworkConfigDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_CONFIGUR_NETWORK };
#endif

private:
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent *Event);

private:
    HICON m_hIcon;
    OcGigeDevice* mDevice;
    OcGigeNetworkInterfaceConfig* mInterface;

    bool mDHCPCapabilityEnable;
    bool mPersistentIPCapabilityEnable;

    bool mDHCPConfigurationEnable;
    bool mPersistentIPConfigurationEnable;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnPaint();
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedOk2();
    afx_msg void OnBnClickedCheckNetconfigPersistentip();
    afx_msg void OnClose();
    afx_msg void OnBnClickedCancel2();
};
