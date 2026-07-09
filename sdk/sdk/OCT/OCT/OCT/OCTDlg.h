
// OCTDlg.h : 头文件
//

#pragma once
#include "OcDeviceLib.h"
#include "OcDevice.h"
#include "DlgPicDisplayCtrl.h"
#include "DeviceListDlg.h"
#include "DeviceDisplayDlg.h"
#include "GenICamMenuDlg.h"
#include "DeviceStatusDlg.h"
#include "DebugCommunicationDlg.h"
#include "CaptureCardCtrlDlg.h"

// COCTDlg 对话框
class COCTDlg : public CDialog, public AttentionBox
{
// 构造
public:
    COCTDlg(CWnd* pParent = NULL);    // 标准构造函数
    virtual ~COCTDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_OCT_DIALOG };
#endif

    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
    HICON m_hIcon;
    bool OnInitFinish;
    LONG mDlgMinWidth;
    LONG mDlgMinHeight;

    // 生成的消息映射函数
    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpMMI);
    afx_msg void OnFileExit();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnInitMenu(CMenu* pMenu);
    afx_msg void OnMenuControlWindows_1();
    afx_msg void OnMenuControlWindows_2();
    afx_msg void OnMenuControlWindows_4();
    afx_msg void OnFramerate30hz();
    afx_msg void OnFramerate60hz();
    afx_msg void OnFramerate1hz();
    afx_msg void OnFramerate0hz();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnTcnSelchangeTabMainStatus(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnControlFiletransfer();

private:
    enum {TabDeviceList = 0, TabGenICamControl, TabDeviceStatus};
    CMenu mMenuMain;
    CTabCtrl mTabMainStatus;
    CStatic mDisplayGroupBox;
    CEdit mStreamMsg;
    LONG mTabMainStatusDlgWidth;
    double mTabDlgWidthPersent;
    GenICamMenuDlg* mGenICamMenuDlg;
    GenICamMenuDlg* mEmptyDlg;
    DeviceStatusDlg* mDeviceStatusDlg;
    DeviceStatusDlg* mDeviceStatusEmptyDlg;
    DebugCommunicationDlg* mDebugDlg;

    COLORREF mDlgBkColor;
    LONG mItemSpacing;
    LONG mShortCutHeight;

private:
    CRect mMouseCheckRect;
    bool mMouseDraging;

private:
    void ReDrawAll();
    void DrawShortCutItem(CDC* dc, LONG DlgWidth);
    void DrawStatusTab();
    void DrawDisplayDlg();

private:
    void MenuControlWindowRefresh();
    void MenuControlFrameRateRefresh();
    
public:
    CFont *mBaseFont;
    LONG mBaseFontHeight;
    DeviceListDlg mDeviceListDlg;
    DeviceDisplayDlg mDeviceDisDlg;
    CaptureCardCtrlDlg * mCardDlg;
    void SetControlDlg(GenICamMenuDlg* Dlg);
    void SetStatusDlg(DeviceStatusDlg* Dlg);
    afx_msg void OnControlDebugcommunication();
    afx_msg void OnControlSavexmlfile();
    afx_msg void OnControlAutoconnect();
    virtual void OnCancel();
    afx_msg void OnBayerNormal();
    afx_msg void OnBayerVariablenumberofgradients();
    afx_msg void OnBayerEdge();
    afx_msg LRESULT OnStreammsgrefresh(WPARAM wParam, LPARAM lParam);
    afx_msg void OnEnSetfocusEditMainStreammsg();
    afx_msg void OnControlSetting();
    afx_msg void OnHelpAbout();
    afx_msg void OnControlCrossnetworksetting();
    afx_msg void OnControlCaptureoption();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnControlCapturecardsetting();
    afx_msg LRESULT OnStopstreammsgrefresh(WPARAM wParam, LPARAM lParam);
};
