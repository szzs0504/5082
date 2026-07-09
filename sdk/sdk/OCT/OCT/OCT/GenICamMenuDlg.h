#pragma once

#include "GenICamDlg.h"
#include "OcDeviceLib.h"
#include "OcDevice.h"


// GenICamMenuDlg 对话框

class COCTDlg;

class GenICamMenuDlg : public GenICamDlg, OcDeviceEvent
{
    DECLARE_DYNAMIC(GenICamMenuDlg)

public:
    GenICamMenuDlg(CWnd* pParent /*= NULL*/, OcDevice* Device);   // 标准构造函数
    virtual ~GenICamMenuDlg();

    DECLARE_MESSAGE_MAP()
public:
    virtual BOOL OnInitDialog();
    afx_msg LRESULT OnAcquisitionstart(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAcquisitionstop(WPARAM wParam, LPARAM lParam);

private:
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent* Event);


private:
    COCTDlg *mOCTDlg;
    OcDevice* mDevice;

};
