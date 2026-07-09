#pragma once


// NetworkAddressDlg 对话框

class NetworkAddressDlg : public CDialog
{
    DECLARE_DYNAMIC(NetworkAddressDlg)

public:
    NetworkAddressDlg(CWnd* pParent = NULL);   // 标准构造函数
    NetworkAddressDlg(CString NetworkAddress, CWnd* pParent = NULL);
    virtual ~NetworkAddressDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_NETWORKADDR };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnBnClickedOk();

    CString mNetworkAddress;
    virtual BOOL OnInitDialog();
};
