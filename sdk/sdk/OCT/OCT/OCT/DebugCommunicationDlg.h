#pragma once

#include "OcDeviceLib.h"
#include "OcDevice.h"
#include "DeviceSelectDlg.h"
// DebugCommunicationDlg 对话框

class CaptureCardCtrlDlg;

class DebugCommunicationDlg : public CDialog, AttentionBox, OcGenIEventCallBack
{
    DECLARE_DYNAMIC(DebugCommunicationDlg)

public:
    DebugCommunicationDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~DebugCommunicationDlg();

    OcDevice* mDevice;
    DeviceSelectDlg* mDeviceSelDlg;
    CaptureCardCtrlDlg * mCardDlg;

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_DEBUG_COMMUNICATION };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

private:
    HICON m_hIcon;
    CButton mSendButton;
    CButton mClearScreenButton;
    CComboBox mPortSelCombo;
    CComboBox mEventSelCombo;
    CComboBox mInputFormatCombo;
    CComboBox mOutputFormatCombo;
    CEdit mSendEdit;
    CEdit mDisplayEdit;
    CStatic mStaticControl;
    CStatic mStaticInput;
    CStatic mStaticDisplay;
    CButton mEntryCheck;
    CButton mNewLineCheck;

private:
    int mPortCurSel;
    int mEventCurSel;
    int mInputFormatCurSel;
    int mOutputFormatCurSel;
    int mEntryCurCheck;
    int mNewLineCurCheck;
    CString mSendEditString;

private:
    OcGenINodeMap* mNodeMap;
    OcGenIRegister* mDownStreamData;
    OcGenIEnumeration *mEventAvailable;
    CString mPortName;
    CString mEventName;
    bool mSendEnable;
    int64_t mDownStreamDataSize;
    int64_t mEventID;
    std::mutex mEditBufferMutex;
    std::vector<OcString>mDebugBufList;

private:
    void OnGenICamEvent(OcDevice *SDevice, OcGenIEventCallBack::EventParam Event);
    void OnGenICamEvent(OcCaptureCard *SCaptureCard, EventParam Event);
    void PortStateIni();
    void EventStateIni();
    void PortStateRefresh();
    void EventStateRefresh();
    bool ChgStringToHex(char *Str, UINT8 *Hex, int BufferSize, int *Size);
    void GetSelLineID(int &Start, int &End);
    bool SendOneLineCmd(int LineNum);

private:
    LONG mItemSpacing;
    LONG mBoundaryPos;
    LONG mBoundaryMin;
    bool OnInitFinish;
    CRect mMouseCheckRect;
    bool mMouseDraging;

private:
    void CalcItemRect();
    void ControlItmeMove(CWnd* Item, LONG HeightOffset);
    void RedrawItem();

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedButtondDebugcomSend();
    afx_msg void OnCbnSelchangeComboDebugcomPortsel();
    afx_msg void OnBnClickedButton();
    afx_msg void OnPaint();
    afx_msg LRESULT OnDeviceDisconnect(WPARAM wParam, LPARAM lParam);
    afx_msg void OnCbnSelchangeComboDebugcomEventsel();
    virtual void OnCancel();
    afx_msg LRESULT OnDebugmsgrefresh(WPARAM wParam, LPARAM lParam);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO* lpMMI);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
};
