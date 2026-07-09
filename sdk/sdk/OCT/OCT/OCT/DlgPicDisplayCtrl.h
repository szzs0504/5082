#pragma once
#include "afxwin.h"

#include "OcDevice.h"
#include "OcGigeStream.h"
#include "DeviceStatusDlg.h"
#include "StreamPipeLine.h"
#include "MenuSettingDlg.h"
#include "DeviceCaptureDlg.h"
#include "OcImageMat.h"
#include "OcImageConver.h"

class COCTDlg;

class DlgPicDisplayCtrl :
    public CDialog, AttentionBox
{
public:
    DlgPicDisplayCtrl(CWnd* pParent, OcDevice* Device, CStatic* PictureItem);
    virtual ~DlgPicDisplayCtrl();

    void CalcDisplayRect(double Zoom = 0.0);
    void DrawPicture();
    void DrawPicture(CDC* dc);
    bool Start();
    bool Stop();
    bool IsStreaming();
    bool SetFrameRate(double fps);
    void SetIniParam(MenuSettingDlg* Setting);
    void MouseWheel(POINT MousePt, int Step);
    void MoveROI(CPoint Offset);
    void MouseLButtonDown();

    bool IsZoomEffect();
    bool IsSuitableZoom();
    void SetSuitableZoom();
    void SetZoom(double Zoom);
    double GetZoom();

    OcResult CaptureStart();
    OcResult CaptureStop();
    bool IsCapturing();
    bool IsCaptureCardDevice();
    void GetCaptureMsg(CString &Msg);
    OcResult CaptureOnce();
    void CaptureError();

    DeviceStatusDlg* mDeviceStatusDlg;
    OcImageConverParam* mIspParam;
    DeviceCaptureControl mCaptureCtrl;
    OcStream::StreamStateMsg mLastStreamState;

private:
    void RefreshGigeStreamParam(OcGigeStream* Stream);
    void RefreshU3vStreamParam(OcU3VStream* Stream);
    void RefreshZoom();
    void RefreshROI(double NewZoom, POINT *MousePt = NULL);
    void RefreshDispalyArea();
    OcImageMat GetDisplayMat();

private:
    OcImageConverPlatform * mConverPlatform;
    OcImageMat mRgbImage;
    OcImageMat mConstOrgImage;
    CRect mRgbImageROI;
    CRect mDisplayRect;


    POINT mItemPicDisplayStartPot;
    BITMAPINFO mBitInfo;
    double mFrameRate;
    bool mStreamingFlg;

    double mCurZoom;
    double mMinZoom;
    double mMaxZoom;

    bool mCaptureOnceEnable;

private:
    CWnd* mParent;
    COCTDlg* mMainDlg;
    MenuSettingDlg* mIniSetting;
    CStatic* mPictureItem;
    OcDevice* mDevice;
    OcGenINodeMap* mNodeMap;
    CRect mItemEffectRect;

    CPoint mMouseMovePt;
    CRect mROILButton;

private:
    static DWORD WINAPI DisplayThreadHandle(LPVOID lpParam);
    bool mStartThread;
    HANDLE mHandle;
    std::mutex mDisplayMutex;

};

