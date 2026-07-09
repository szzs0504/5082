#pragma once


// ProgressDlg 对话框

class ProgressDlg : public CDialog
{
    DECLARE_DYNAMIC(ProgressDlg)

public:
    ProgressDlg(CString Title, uint32_t MaxCount, CWnd* pParent = NULL);   // 标准构造函数
    virtual ~ProgressDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_PROGRESS };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

private:
    HICON m_hIcon;
    CProgressCtrl mProgress;
    CStatic mProgressCounter;
    bool mCloseEnable;
    CString mTitle;
    uint32_t mMaxCount;

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnClose();

    void SetCurPos(uint32_t Pos);
    void CloseDlg();
};
