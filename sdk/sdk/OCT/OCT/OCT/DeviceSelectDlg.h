#pragma once

#include "DeviceDisplayDlg.h"
// DeviceSelectDlg 对话框

class DeviceSelectDlg : public CDialog, AttentionBox, OcDeviceEvent
{
    DECLARE_DYNAMIC(DeviceSelectDlg)

public:
    typedef enum
    {
        NoStream = 0x01,
        Streaming = 0x02,
        NoCareStream = NoStream|Streaming,

        Mask = NoCareStream,
    }FilterType;

    virtual ~DeviceSelectDlg();

    static DeviceSelectDlg* CreateDeviceSelDlg(CWnd* pParent, FilterType Type);

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_DEVICE_SELECT };
#endif

protected:
    virtual BOOL OnInitDialog();
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

public:
    CString GetTitle();
    DeviceDisplayDlg::WindowParam mSelectWindow;

private:
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent*);

private:
    DeviceSelectDlg(CWnd* pParent, FilterType Type);   // 标准构造函数
    CWnd* mParent;
    HICON m_hIcon;
    FilterType mType;
    DeviceDisplayDlg* mDeviceDisplayDlg;
    CComboBox mEditDeviceList;
    virtual void OnOK();

};
