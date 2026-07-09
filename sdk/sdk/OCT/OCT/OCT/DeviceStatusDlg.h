#pragma once
#include <vector>

#include "OcDevice.h"
#include "OcStreamImage.h"

// DeviceStatusDlg 对话框

class DeviceStatusDlg;

class StatusItem
{
public:
    typedef struct
    {
        OcGenINode* Node;
        CString Value;
    }FunInParam;

    typedef void(DeviceStatusDlg::*CallBkFunc)(StatusItem::FunInParam *);

    typedef struct
    {
        DeviceStatusDlg* ParentWnd;
        CRect Rect;
        CFont* Font;
        CallBkFunc Func;
        OcGenINode* Node;
        CString Title;
    }StatusParam;
    StatusItem(StatusParam&);
    virtual ~StatusItem();

    void Draw(CDC* dc);

private:
    StatusParam mParam;
};

class StatusCategory
{
public:
    typedef struct
    {
        CRect Rect;
        CFont* Font;
        CString Title;
    }CategoryParam;
    StatusCategory(CategoryParam&);
    virtual ~StatusCategory();

    void Draw(CDC* dc);
    void DrawList(CDC* dc);

public:
    std::vector<StatusItem*>StatusItemList;

private:
    CategoryParam mParam;
};

class DeviceStatusDlg : public CDialog
{
    DECLARE_DYNAMIC(DeviceStatusDlg)

public:
    DeviceStatusDlg(CWnd* pParent /*= NULL*/, OcDevice* Device);   // 标准构造函数
    virtual ~DeviceStatusDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_STATUS };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()
public:
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);

    void RefreshStreamInfo(OcStreamImage* Image, double OutputFps);
    void RefreshStreamMessage(double OutputFps, OcString & ErrorMsg);
    void GetStreamMessageString(CString &Msg);
    void SetStreamMessageString(CString &Msg);
    uint32_t GetStreamMsgLineNum();

private:
    void DrawBackGround();
    void ItemBitMapPaint();
    void CreateBitMap();
    void RefreshScroll();

private:
    void RefreshPicRect(void);
    CRect GetItemRect();
    StatusCategory* CreateCategory(CString Title);
    StatusItem* CreateItem(StatusItem::StatusParam &Param);
    StatusItem* CreateItem(CString Title, OcGenINode* Node, StatusItem::CallBkFunc Func);
    StatusItem* CreateItem(CString Title, StatusItem::CallBkFunc Func);
    void CreateCategoryList(void);
    void CreateUSBStatusList(void);
    void CreateLocalNetWorkMessageList(void);
    void CreateDeviceNetWorkMessageList(void);
    void CreateProtocolBaseStatusList(void);
    void CreateStreamStatusList(void);

private:
    void GetU3VDeviceName(StatusItem::FunInParam* Param);
    void GetU3VDeviceSpeed(StatusItem::FunInParam* Param);
    void GetU3VDeviceMaxCurrent(StatusItem::FunInParam* Param);
    void GetU3VDeviceGUID(StatusItem::FunInParam* Param);

    void GetLocalNetworkDescription(StatusItem::FunInParam* Param);
    void GetLocalNetworkMac(StatusItem::FunInParam* Param);
    void GetLocalNetworkIP(StatusItem::FunInParam* Param);
    void GetLocalNetworkSubnetMask(StatusItem::FunInParam* Param);
    void GetLocalNetworkGateway(StatusItem::FunInParam* Param);
    void GetDeviceNetworkMac(StatusItem::FunInParam* Param);
    void GetDeviceNetworkIP(StatusItem::FunInParam* Param);
    void GetDeviceNetworkSubnetMask(StatusItem::FunInParam* Param);
    void GetDeviceNetworkGateway(StatusItem::FunInParam* Param);

    void GetDeviceVendorName(StatusItem::FunInParam* Param);
    void GetDeviceModelName(StatusItem::FunInParam* Param);
    void GetDeviceFamilyName(StatusItem::FunInParam* Param);
    void GetDeviceManufacturerInfo(StatusItem::FunInParam* Param);
    void GetDeviceVersion(StatusItem::FunInParam* Param);
    void GetDeviceSerialNumber(StatusItem::FunInParam* Param);
    void GetDeviceUserID(StatusItem::FunInParam* Param);

    void GetStreamPixelFormat(StatusItem::FunInParam* Param);
    void GetStreamResolution(StatusItem::FunInParam* Param);
    void GetStreamStartPos(StatusItem::FunInParam* Param);
    void GetStreamFrameCounter(StatusItem::FunInParam* Param);
    void GetStreamReadyFrameCounter(StatusItem::FunInParam* Param);
    void GetStreamErrorFrameCounter(StatusItem::FunInParam* Param);
    void GetStreamBandWidth(StatusItem::FunInParam* Param);
    void GetStreamInputFps(StatusItem::FunInParam* Param);
    void GetStreamOutputFps(StatusItem::FunInParam* Param);
    void GetStreamResendRequestCount(StatusItem::FunInParam* Param);
    void GetStreamResendRequestPacketCount(StatusItem::FunInParam* Param);
    void GetStreamResendRecoverPacketCount(StatusItem::FunInParam* Param);

private:
    CString mStreamMsg;
    CStatic mStatusMap;
    CRect mStatusMapRect;
    CScrollBar mStatusScrollBar;
    CBrush mBrush;
    CPen mPen;
    CFont mCategoryFont;
    CFont mItemFont;
    CBitmap* mStatusBitMap;
    std::vector<StatusCategory*>mCategoryList;

private:
    LONG mItemHeight;
    size_t mDisplayItemNum;
    size_t mAllItemNum;
    LONG mShowStartIndex;
    bool OnInitFinish;

private:
    OcDevice* mDevice;
    bool mStreamInfoValid;
    uint64_t mPixelFormat;
    uint64_t mImageResolution[2];
    uint64_t mImageStartPosition[2];
    double mOutputFps;
    std::mutex mMsgEditLock;
public:
};





