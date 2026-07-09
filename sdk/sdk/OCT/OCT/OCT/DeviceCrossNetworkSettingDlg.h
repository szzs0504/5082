#pragma once

#include "OcDevice.h"
// DeviceCrossNetworkSettingDlg 对话框

class DeviceCrossNetworkSettingDlg : public CDialog , AttentionBox
{
    DECLARE_DYNAMIC(DeviceCrossNetworkSettingDlg)

public:
    DeviceCrossNetworkSettingDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~DeviceCrossNetworkSettingDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_CROSSNETWORKSETTING };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedButtonCrossnetworkAdd();
    afx_msg void OnBnClickedButtonCrossnetworkDelete();
    afx_msg void OnNMDblclkListCrossnetworksetting(NMHDR *pNMHDR, LRESULT *pResult);

public:
    void GetCrossNetworkIPList(std::vector<OcString>&IPList);

private:
    HICON m_hIcon;
    CListCtrl mCrossNetworkIPList;
    std::vector<OcString>mIPList;
    std::mutex mIPListMutex;
};
