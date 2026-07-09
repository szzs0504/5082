#pragma once

#include "OcDeviceDiscovery.h"
#include "OcDevice.h"
#include "RightButtonMenuCtrl.h"
#include "DeviceCrossNetworkSettingDlg.h"

// DeviceListDlg 对话框

class DeviceDisplayDlg;
class COCTDlg;

class DeviceListDlg : public CDialog
{
    DECLARE_DYNAMIC(DeviceListDlg)

public:
    DeviceListDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~DeviceListDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_DEVICELIST };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    virtual BOOL OnInitDialog();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnNMClickTreeDevicelist(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnNMRClickTreeDevicelist(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnNMDblclkTreeDevicelist(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg LRESULT OnUserRefreshState(WPARAM wParam, LPARAM lParam);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnRBMenuDone(UINT uID);

private:
    CTreeCtrl mDeviceTree;
    HTREEITEM mRoot;
    HTREEITEM mGige;
    HTREEITEM mU3V;
    std::vector<OcString*>mDevicePath;

    RightButtonMenuCtrl* mRBMenuCtrl;
    DeviceDisplayDlg* mDeviceDisDlg;
    DeviceCrossNetworkSettingDlg mDeviceCrossNetworkSetting;

private:
    COCTDlg * mOctDlg;
    OcDeviceDiscovery *mDeviceDiscovery;
    bool OnInitFinish;

private:
    void ExpandAllTree(HTREEITEM hTreeItem);
    void DeleteAllTree(HTREEITEM hTreeItem);

    static DWORD WINAPI RefreshThreadHandle(LPVOID lpParam);
    bool mStartThread;
    HANDLE mHandle;

    void RefreshDeviceList();

public:
    typedef enum
    {
        CanNotConnect = 0,
        CanConnect,
        Connecting,
    }ConnectStatus;

    typedef struct
    {
        CString ItemName;
        OcDeviceInfo* Info;
        ConnectStatus Status;
        HTREEITEM TreeItem;
    }DeviceStatus;

    std::vector<DeviceStatus>mDeviceList;
    std::mutex mDeviceListDlgMutex;
    bool SetSelTreeItem(OcDeviceInfo* Info);
    bool CloneDeviceList(std::vector<DeviceStatus>&List);
    void DestroyDeviceList(std::vector<DeviceStatus>&List);
    void OpenCrossNetworkSettingDlg();

private:
    DeviceStatus GetStatus(OcDeviceInfo* Info);
public:
    afx_msg void OnPaint();
protected:
    afx_msg LRESULT OnGigedeviceforceip(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnDevicelistrefresh(WPARAM wParam, LPARAM lParam);
public:
};
