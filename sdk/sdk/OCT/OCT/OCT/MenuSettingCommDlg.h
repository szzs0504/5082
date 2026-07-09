#pragma once

#include "OcDevice.h"

// MenuSettingCommDlg 对话框

class MenuSettingCommDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(MenuSettingCommDlg)

public:
    MenuSettingCommDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~MenuSettingCommDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_SETTING_COMM };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

private:
    CComboBox mHeartbeatEnableItem;
    CEdit mHeartbeatTimeOutItem;
    CEdit mCmdRetryCntItem;
    CEdit mStreamBufferCntItem;

public:
    typedef struct
    {
        bool HeartbeatEnable;
        uint32_t HeartbeatTimeOut;
        uint32_t CmdRetryCnt;
        uint32_t StreamBufferCnt;
    }CommParam;

    CommParam mCommParam;

    void Set();

    afx_msg void OnPaint();
    afx_msg void OnCbnSelchangeComboSetcommHeartenable();
    virtual BOOL OnInitDialog();
    afx_msg void OnEnKillfocusEditSetcommHearttimeout();
    afx_msg void OnEnKillfocusEditSetcommCmdretrycnt();
    afx_msg void OnEnKillfocusEditSetStreambuffercnt();
};
