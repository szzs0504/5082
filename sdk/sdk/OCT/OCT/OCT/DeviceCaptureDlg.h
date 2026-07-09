#pragma once

#include "OcDeviceLib.h"
#include "OcDevice.h"
#include "OcStreamImage.h"
#include "OcImageConver.h"

class DeviceSelectDlg;

class DeviceCaptureControl
{
public:
    DeviceCaptureControl();
    virtual ~DeviceCaptureControl();

    OcResult SetConver(OcImageConverPlatform * Conver);
    OcResult CaptureStart();
    OcResult CaptureStop();
    bool IsCapturing();
    bool IsCapturingToDDR();
    bool IsCaptureOver();
    OcResult GetCapturingError();
    void Capture(OcStreamBuffer* Buffer);
    void GetCaptureMsg(CString &Msg);

    OcResult CaptureOneFrame(OcStreamBuffer* Buffer);
    OcResult GetCaptureOnceResult();

private:
    friend class DeviceCaptureDlg;
    typedef enum _ImageFormat_
    {
        BMP = 0,
        JPEG,
        Raw,
    }ImageFormat;

    typedef enum _CaptureType_
    {
        IntervalFrames = 0,
        IntervalTime,
        CaptureToDDR,
        CaptureToHDD,
    }CaptureType;

    CString mFilePath;
    ImageFormat mImageFormat;
    CaptureType mCaptureType;

    uint32_t mIntervalFrameNum;
    uint32_t mIntervalTimeMs;
    uint32_t mCaptureDDRFrameNum;

private:
    typedef struct _CaptureParam_
    {
        CString FileName;
        OcStreamBuffer *Buffer;
    }CaptureParam;

    void CaptureIni();
    bool IsNeedCapture(OcStreamImage *Image);
    CString GetFileName(OcStreamImage *Image);
    OcResult SaveBufferToDDR(CaptureParam & Param);
    OcResult SaveBufferToHDD(CaptureParam &Param);
    OcResult SaveRGB(OcStreamBuffer *Buffer, CString &FileName);
    OcResult SaveRaw(OcStreamBuffer *Buffer, CString &FileName);
    uint64_t GetFileSize(CString &FileName);

private:
    typedef enum _CaptureState_
    {
        Stop = 0,
        Capturing,
        SaveFile,
    }CaptureState;

    uint64_t mHaveCaptureNum;
    int64_t mLastCaptureTime;
    uint64_t mLastCaptureBlockID;
    CString mFileNameHeader;
    CString mFileSuffix;
    OcImageConverPlatform *mConver;
    CaptureState mCurState;
    std::mutex mStateMutex;
    std::vector<CaptureParam>mDDRBufferList;
    LARGE_INTEGER mFreq;
    OcResult mCapturingResult;
    OcResult mCaptureOnceResult;
    bool mCaptureOver;
    uint64_t mCaptureFileSize;
};



// DeviceCaptureDlg 对话框

class DeviceCaptureDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(DeviceCaptureDlg)

public:
    DeviceCaptureDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~DeviceCaptureDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_CONTROL_CAPTURE };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

private:

private:
    HICON m_hIcon;
    DeviceSelectDlg* mDevSelDlg;
    DeviceCaptureControl* mDeviceCapCtrl;

    CComboBox mImageTypeBox;
    
    DeviceCaptureControl::CaptureType mCptureType;

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg LRESULT OnDevicedisconnect(WPARAM wParam, LPARAM lParam);
    afx_msg void OnBnClickedButtonControlcaptureLocalpath();
    afx_msg void OnBnClickedRadioControlcaptureOnebyframe();
    afx_msg void OnBnClickedRadioControlcaptureOnebytime();
    afx_msg void OnBnClickedRadioControlcaptureInddr();
    afx_msg void OnBnClickedRadioContrlcaptureTohdd();
    afx_msg void OnBnClickedOk();
    afx_msg void OnEnKillfocusEditControlcaptureFramecnt();
    afx_msg void OnEnKillfocusEditControlcaptureOnebytime();
    afx_msg void OnEnKillfocusEditControlcaptureInddr();
};


