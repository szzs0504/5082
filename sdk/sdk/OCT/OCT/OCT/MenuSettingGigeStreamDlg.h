#pragma once

#include "OcDevice.h"

// MenuSettingGigeStreamDlg 对话框

class MenuSettingGigeStreamDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(MenuSettingGigeStreamDlg)

public:
    MenuSettingGigeStreamDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~MenuSettingGigeStreamDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_SETTING_GIGESTREAM };
#endif

public:
    typedef struct
    {
        bool PacketResendEnable;
        uint32_t PacketResendTimeout;
        int RetrieveBufferMode;
        bool StreamPacketSetEnable;
        uint32_t StreamPacketSize;
    }GigeStreamParam;

    GigeStreamParam mStreamParam;

    void Set();

private:
    CComboBox mPacketResendEnableItem;
    CEdit mPacketResendTimeoutItem;
    CComboBox mRetrieveBufferMode;
    CButton mStreamPacketSetEnableItem;
    CEdit mStreamPacketSizeItem;
    CStatic mStaticStreamPacketSize;

private:
    int32_t mPacketSizeTime;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnCbnSelchangeComboSetPacketresendenable();
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg void OnBnClickedCheckSetStreampacketsize();
    afx_msg void OnEnKillfocusEditSetStreampacketsize();
    afx_msg void OnEnChangeEditSetStreampacketsize();
    afx_msg void OnCbnSelchangeComboSetRetrievebufmode();
};
