#pragma once

#include "GenICamDlg.h"
#include "DebugCommunicationDlg.h"

class COCTDlg;
class OcCaptureCardInfo;
class DebugCommunicationDlg;

// CaptureCardCtrlDlg 对话框

class CaptureCardCtrlDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(CaptureCardCtrlDlg)

public:
    CaptureCardCtrlDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~CaptureCardCtrlDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_CAPTURECARD_CONTROL };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

public:
    OcResult SetCrossNetworkIPList(std::vector<OcString>&IPList);
    OcResult GetDeviceInfoList(std::vector<OcDeviceInfo*>&DeviceList);
    OcResult CreateDevice(OcDeviceInfo * Info, OcDevice *& Device);
    OcGenINodeMap * GetCurSelNodeMap() const;

private:
    HICON m_hIcon;
    CComboBox mCardSelBox;
    CListCtrl mPCIeMsg;
    CStatic mCardCtrlBox;
    CMenu mMenu;
    DebugCommunicationDlg * mDebugDlg;

private:
    COCTDlg *mOCTDlg;
    int mCurSelectID;
    CRect mOffsetRect;


#ifdef CAPTURECARD_ENABLE

private:
    std::vector<OcCaptureCardInfo*>mCardInfoList;
    typedef struct _CardParam_
    {
        OcCaptureCard * Card;
        GenICamDlg * CtrlDlg;
    }CardParam;
    std::vector<CardParam>mCardList;

private:
    void FindCaptureCard();
    void CreateControlMenuMap(int ID, OcCaptureCard * Card);
    void RefreshDlg();

#endif // CAPTURECARD_ENABLE

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnCbnSelchangeComboCardSel();
    afx_msg void OnBnClickedButtonCardConnect();
    afx_msg void OnBnClickedButtonCardDisconnect();
    afx_msg void OnClose();
    afx_msg void OnInitMenu(CMenu* pMenu);
    afx_msg void OnCardcontrolDebugcommunication();
    afx_msg void OnCardcontrolFiletransfer();
};
