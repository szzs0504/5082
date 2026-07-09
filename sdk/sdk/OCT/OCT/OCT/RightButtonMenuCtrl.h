#pragma once

#include <vector>

#include "OcDevice.h"

class COCTDlg;
class DeviceListDlg;
class DeviceDisplayDlg;

class RightButtonMenuCtrl : AttentionBox
{
public:
    typedef enum
    {
        DeviceListMenu = 0,
        DisplayWindowMenu,
    }RightButtonType;

    RightButtonMenuCtrl(CWnd* pParent, RightButtonType Type);
    ~RightButtonMenuCtrl();

    void CreateMenu(CPoint MousePoint, size_t Index);
    void OnCommand(UINT nID);

private:
    CWnd* mParent;
    RightButtonType mType;
    COCTDlg* mOCTDlg;
    DeviceListDlg* mDeviceListDlg;
    DeviceDisplayDlg* mDeviceDisplayDlg;
    UINT mMenuID;
    size_t mIndex;

    typedef struct
    {
        CString ItemName;
        OcDeviceInfo* Info;
        uint32_t Status;
    }DeviceStatus;

    std::vector<DeviceStatus>mDeviceStatusList;

    typedef void(RightButtonMenuCtrl::*Func)(UINT);
    std::vector<Func>mCommandFuncList;

    UINT mZoomStartID;

private:
    void CreateConnectSubMenu(CMenu &SubMenu);
    void CreateZoomSubMenu(CMenu &SubMenu);
    void AddMenu(CMenu &SubMenu, CString MenuName, Func CommandFunc, UINT Flag);
    bool IsConnecting(size_t Index);
    bool CanConnect(size_t Index);
    bool IsStreaming();
    bool IpCanBeConfiguraed();
    bool IsWriteable(size_t Index);
    bool IsWindowFree();
    bool IsCapturing();
    size_t GetWindowID();
    bool IsZoomEnable();

private:
    void ConnectCmdFunc(UINT nID);
    void DisConnectCmdFunc(UINT nID);
    void Start(UINT nID);
    void Stop(UINT nID);
    void SetIP(UINT nID);
    void NetworkConfig(UINT nID);
    void Zoom(UINT nID);
    void CaptureStart(UINT nID);
    void CaptureStop(UINT nID);
    void CaptureOnce(UINT nID);
};

