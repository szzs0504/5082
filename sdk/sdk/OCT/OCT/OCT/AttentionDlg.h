#pragma once

#include "OcDevice.h"
// AttentionDlg 对话框

class AttentionDlg : public CDialog
{
    DECLARE_DYNAMIC(AttentionDlg)

public:
    //AttentionDlg(CWnd* pParent = NULL);   // 标准构造函数
    AttentionDlg(CWnd* pParent, CString Message, CString Title, uint32_t Flag);
    virtual ~AttentionDlg();
    
// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_ATTENTION };
#endif

private:
    void RefreshIcon();
    void RefreshSize();
    void RefreshPos();

private:
    HICON m_hIcon;

    CEdit mAttentionMsg;
    CStatic mPicIcon;
    CButton mOKButton;
    CFont mEditFont;

    CString mMessage;
    CString mTitle;
    uint32_t mFlag;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    virtual BOOL OnInitDialog();
    afx_msg void OnEnSetfocusEditAttention();
};


class AttentionBox
{
public:
    AttentionBox(CWnd* pParent = NULL);
    virtual~AttentionBox();

public:
    INT_PTR CreateAttentionBox(CString Message, CString Title = _T("Error"), uint32_t Flag = MB_OK | MB_ICONHAND, bool DoModal = true);

protected:
    void CloseAllAttentiongDlg();

private:

    INT_PTR DoModalCreateBox(CString Message, CString Title, uint32_t Flag);
    INT_PTR NormalCreateBox(CString Message, CString Title, uint32_t Flag);

private:
    CWnd *mParent;
    typedef struct
    {
        bool DoModal;
        AttentionDlg* Dlg;
    }AttentionCtrl;
    std::mutex mMutex;
    std::vector<AttentionCtrl>mDlgList;

};
