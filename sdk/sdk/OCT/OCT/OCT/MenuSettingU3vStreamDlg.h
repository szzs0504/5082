#pragma once


// MenuSettingU3vStreamDlg 对话框

class MenuSettingU3vStreamDlg : public CDialogEx, AttentionBox
{
	DECLARE_DYNAMIC(MenuSettingU3vStreamDlg)

public:
	MenuSettingU3vStreamDlg(CWnd* pParent = NULL);   // 标准构造函数
	virtual ~MenuSettingU3vStreamDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DIALOG_SETTING_U3VSTREAM };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
    typedef struct
    {
        int RetrieveBufferMode;
    }U3vStreamParam;

    U3vStreamParam mStreamParam;

    void Set();

private:
    CComboBox mRetrieveBufferMode;
public:
    afx_msg void OnCbnSelchangeComboSetRetrievebufmode();
    virtual BOOL OnInitDialog();
};
