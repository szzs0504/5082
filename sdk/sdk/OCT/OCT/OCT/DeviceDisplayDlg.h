#pragma once

#include "DlgPicDisplayCtrl.h"
#include "OcDevice.h"
#include "RightButtonMenuCtrl.h"
#include "DeviceListDlg.h"
#include "GenICamMenuDlg.h"
#include "DeviceStatusDlg.h"
#include "MenuSettingDlg.h"

// DeviceDisplayDlg 对话框

class COCTDlg;

class DeviceDisplayDlg : public CDialog, AttentionBox, OcDeviceEvent
{
    DECLARE_DYNAMIC(DeviceDisplayDlg)

public:
    DeviceDisplayDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~DeviceDisplayDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_DISPLAY };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnPaint();
    virtual BOOL OnInitDialog();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnRBMenuDone(UINT uID);
    afx_msg LRESULT OnDevicePictureRefresh(WPARAM wParam, LPARAM lParam);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg LRESULT OnDeviceConnectLost(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnDeviceStreamLost(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnDeviceDiscovery(WPARAM wParam, LPARAM lParam);
    virtual BOOL PreTranslateMessage(MSG* pMsg);

public:
    typedef enum
    {
        Free = 0,
        Connecting,
        Streaming,
        ConnectLost,
        StreamLost,
    }WindowStatus;

    typedef struct
    {
        CWnd* PicItem;
        CString* Name;
        size_t WindowID;
        WindowStatus Status;
        DlgPicDisplayCtrl* DisCtrl;
        OcDevice* Device;
        GenICamMenuDlg* GenICamMenu;
        DeviceStatusDlg* DeviceStatus;
    }WindowParam;

#define MAX_WINDOW_NUM (4)
    std::vector<WindowParam>mWindowList;
    WindowParam mCurSelWindow;
    size_t GetWindowIDFromInfo(OcDeviceInfo* Info);

    void CloseAllDevice();

    bool CreateAndConnectDevice(size_t Index, OcDeviceInfo* Info, CString Name);
    bool DisConnect(size_t nID);

    bool StartVideoStream(size_t nID);
    bool StopVideoStream(size_t nID);

    bool IsFree(size_t nID);
    bool IsConnecting(size_t nID);
    bool IsStreaming(size_t nID);
    bool SetSelWindow(size_t nID);
    bool SetSelWindow(OcDeviceInfo* Info);

    bool SetAutoConnectEnable(bool Enable);
    bool IsAutoConnect();

    bool SetWindowCount(size_t Count);
    size_t GetWindowCount();
    bool SetFrameRate(double fps);
    double GetFrameRate();
    COCTDlg* mMainDlg;
    MenuSettingDlg mIniSetting;


private:
    void DrawBackGround();
    void DrawPicture();
    void CalcDisplayRect();
    void SetSelWindow(WindowParam &Window);
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent* Event);
    OcResult DeviceRefreshParam(OcDevice* Device);
    bool MouseWheel(MSG * pMsg);
    OcResult RefreshGigeStreamParam(OcGigeDevice * Device);


private:
    bool OnInitFinish;
    LONG mItemSpacing;
    RightButtonMenuCtrl* mRBMenuCtrl;
    DeviceListDlg* mDeviceListDlg;
    double mFrameRate;
    bool mAutoConnectEnable;

    bool mLButtonDown;
    CPoint mMousePt;
protected:
    afx_msg LRESULT OnCapturestop(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCaptureerror(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnRefreshdisplayarea(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAcquisitionstop(WPARAM wParam, LPARAM lParam);
};
