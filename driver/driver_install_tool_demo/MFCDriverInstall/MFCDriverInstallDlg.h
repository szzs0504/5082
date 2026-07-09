
// MFCDriverInstallDlg.h : header file
//

#pragma once
#include "afxwin.h"

//#define MICROVIEW_DRIVER_VESION

#ifdef MICROVIEW_DRIVER_VESION

#define OCAM_U3V_DRV_INF ".\\U3V\\MvU3VDriver.inf"
#define OCAM_GIGE_DRV_INF ".\\Gige\\MvGigeDriver.inf"

#else

#define OCAM_U3V_DRV_INF ".\\U3V\\U3VDriver.inf"
#define OCAM_GIGE_DRV_INF ".\\Gige\\OCTGige.inf"

#endif


// CMFCDriverInstallDlg dialog
class CMFCDriverInstallDlg : public CDialogEx
{
// Construction
public:
    CMFCDriverInstallDlg(CWnd* pParent = NULL);    // standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_MFCDRIVERINSTALL_DIALOG };
#endif

    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support


// Implementation
protected:
    HICON m_hIcon;

    // Generated message map functions
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnBnClickedOk2();
    afx_msg void OnBnClickedOk3();
    CButton GigeInstallButton;
    CButton GigeUninstallButton;
    CStatic GigeDriverInstallState;
    CStatic U3VInstallState;
    CButton U3VInstallCButton;
    CButton U3VUninstallCButton;
    afx_msg void OnBnClickedOkU3vUninstall();
    afx_msg void OnBnClickedOkU3vInstall();
    CStatic GigeVersion;
    CStatic U3VVersion;

    OCTDriverInstall DrvInstall;

    void RenewU3vInstallState();
    void RenewGigeInstallState();
    
};
