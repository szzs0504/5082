#pragma once

#include "OcDevice.h"
#include "OcGigeDeviceInfo.h"

// DeviceConfigureIPDlg 对话框

class DeviceConfigureIPDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(DeviceConfigureIPDlg)

public:
    DeviceConfigureIPDlg(CWnd* pParent /*= NULL*/, OcDeviceInfo *Info);   // 标准构造函数
    virtual ~DeviceConfigureIPDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_CONFIGUR_IP };
#endif

private:
    HICON m_hIcon;
    OcGigeDeviceInfo *mDeviceInfo;
    OcGigeDeviceInfo::NetworkConfig mLocalConfig;
    OcGigeDeviceInfo::NetworkConfig mDeviceConfig;
    DWORD mNewIP;


protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnPaint();
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedOk();
};
