#pragma once

#include "MenuSettingGigeStreamDlg.h"
#include "MenuSettingU3vStreamDlg.h"
#include "MenuSettingCommDlg.h"

// MenuSettingDlg 对话框

class MenuSettingDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(MenuSettingDlg)

public:
    MenuSettingDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~MenuSettingDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_MENU_SETTING };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()


private:
    HICON m_hIcon;
    CTabCtrl mTabMenu;

public:
    MenuSettingCommDlg mCommunication;
    MenuSettingGigeStreamDlg mGigeStream;
    MenuSettingU3vStreamDlg mU3vStream;

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg void OnTcnSelchangeTabMenusetting(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnBnClickedButtonSettingOk();
};
