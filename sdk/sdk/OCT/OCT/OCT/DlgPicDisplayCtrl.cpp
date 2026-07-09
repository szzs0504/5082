#include "stdafx.h"
#include "DlgPicDisplayCtrl.h"
#include "OcU3VDevice.h"
#include "OcGigeDevice.h"
#include "OCTDlg.h"
#include "MenuSettingGigeStreamDlg.h"
#include "MenuSettingU3vStreamDlg.h"
#include "OcU3VStream.h"

//OpenCV jpeg mat ��ת cv::imdecode cv::imencode

OcRect GetOcRect(CRect & Rect)
{
    return OcRect(Rect.left, Rect.top, Rect.right, Rect.bottom);
}

CRect GetCRect(OcRect & Rect)
{
    return CRect(Rect.Left, Rect.Top, Rect.Right, Rect.Bottom);
}

DlgPicDisplayCtrl::DlgPicDisplayCtrl(CWnd* pParent, OcDevice* Device, CStatic* PictureItem)
{
    mParent = pParent;
    mMainDlg = ((DeviceDisplayDlg*)mParent)->mMainDlg;
    mPictureItem = PictureItem;
    mDevice = NULL;
    mNodeMap = NULL;
    mConverPlatform = new OcImageConverPlatform;
    mIspParam = new OcImageConverParam;
    mStartThread = false;
    mHandle = NULL;
    mFrameRate = 30.0;
    mStreamingFlg = false;
    mDeviceStatusDlg = NULL;
    mIniSetting = NULL;
    mCaptureOnceEnable = false;

    mMinZoom = 0.0;
    mCurZoom = 0.0;
    mMaxZoom = 0.0;

    mBitInfo.bmiHeader.biBitCount = 24;
    mBitInfo.bmiHeader.biPlanes = 1;
    mBitInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    mBitInfo.bmiHeader.biCompression = BI_RGB;
    mBitInfo.bmiHeader.biClrImportant = 0;
    mBitInfo.bmiHeader.biClrUsed = 0;
    mBitInfo.bmiHeader.biSizeImage = 0;
    mBitInfo.bmiHeader.biXPelsPerMeter = 0;
    mBitInfo.bmiHeader.biYPelsPerMeter = 0;

    if (!Device->IsConnecting())
        return;
    mDevice = Device;
    mNodeMap = mDevice->GetNodeMap();
}

DlgPicDisplayCtrl::~DlgPicDisplayCtrl()
{
    Stop();
    CaptureStop();
    SAFE_DELETE(mConverPlatform);
    SAFE_DELETE(mIspParam);
}

void DlgPicDisplayCtrl::CalcDisplayRect(double Zoom)
{
    if (!mDevice)
        return;

    mDisplayMutex.lock();
    
    RefreshZoom();
    
    if (Zoom != 0.0)
        RefreshROI(Zoom);
    else
        RefreshROI(mCurZoom);
    
    RefreshDispalyArea();

    mDisplayMutex.unlock();
}

#include "mmsystem.h"

static double GetCurTimeMs(LARGE_INTEGER &Freq)
{
    LARGE_INTEGER CurTime;
    QueryPerformanceCounter(&CurTime);
    return 1000.0 * CurTime.QuadPart / Freq.QuadPart;
}

DWORD DlgPicDisplayCtrl::DisplayThreadHandle(LPVOID lpParam)
{
    //SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);


    OcResult Result;
    DlgPicDisplayCtrl* mThis = (DlgPicDisplayCtrl*)lpParam;
    OcStream* Stream = mThis->mDevice->GetStream();

    int64_t PayloadSize;
    Result = mThis->mNodeMap->GetIntegerRegValue("PayloadSize", PayloadSize);
    if (Result.IsFail())
    {
        mThis->mStartThread = false;
        mThis->mHandle = NULL;
        return 0;
    }

    if (!Stream || !Stream->IsOpen())
    {
        mThis->mStartThread = false;
        mThis->mHandle = NULL;
        return 0;
    }

    OcStreamBuffer* Buffer = NULL;

    LARGE_INTEGER Freq;
    QueryPerformanceFrequency(&Freq);

    double CurTime, FpsTime, Time_100ms, Time_1S;

    size_t OutPutFrameNum = 0;
    double TimeDiff;
    double OneFrameTime;
    double OutPutFps = 0.0;

    StreamPipeLine* PipeLine = new StreamPipeLine(Stream, &mThis->mCaptureCtrl);
    PipeLine->Start();

    FpsTime = GetCurTimeMs(Freq);
    Time_100ms = FpsTime;
    Time_1S = FpsTime;

    OcString ConvertErrorMsg;

    bool RefreshBakGround = true;

    bool RunLastTime = false;

    double TmpFrameRate = mThis->mFrameRate;

    while (!RunLastTime)
    {
        if (!mThis->mStartThread)
            RunLastTime = true;

        if (TmpFrameRate != mThis->mFrameRate)
        {
            TmpFrameRate = mThis->mFrameRate;
            OutPutFrameNum = 0;
        }

        if (0.0 != mThis->mFrameRate)
            OneFrameTime = 1000.0 / mThis->mFrameRate;
        else
            OneFrameTime = 1000.0 / 30.0;

        CurTime = GetCurTimeMs(Freq);
        TimeDiff = abs(CurTime - Time_1S);

        if (!RunLastTime && OutPutFrameNum > uint32_t(TimeDiff / OneFrameTime))
        {
            Sleep(1);
            continue;
        }

        Buffer = PipeLine->RetrieveBuffer();

        if (Buffer && mThis->mCaptureOnceEnable)
        {
            OutputDebugString(_T("[CAPTURE] DisplayThread: CaptureOnce triggered\n"));
            Result = mThis->mCaptureCtrl.CaptureOneFrame(Buffer);
            if (Result.IsFail())
            {
                OutputDebugString(_T("[CAPTURE] DisplayThread: CaptureOnce failed\n"));
                ::PostMessage(mThis->mParent->GetSafeHwnd(), WM_CAPTUREERROR, (WPARAM)lpParam, 0);
            }

            mThis->mCaptureOnceEnable = false;
        }

        if (Buffer)
        {
            if (0 == OutPutFrameNum)
                FpsTime = CurTime;
            if (OcStreamBuffer::Image == Buffer->GetPayloadType())
            {
                mThis->mDisplayMutex.lock();
                //OcSize OrgSize = mThis->mRgbImage.GetSize();
                if (0.0 != mThis->mFrameRate)
                {
                    if (Buffer->GetSize() > (uint64_t)PayloadSize)
                        Result = OcResult(OcResult::FAIL, "Buffer size(%llu) larger than PayloadSize.", Buffer->GetSize());
                    else if (Buffer->GetSize() == 0)
                        Result = OcResult(OcResult::FAIL, "Buffer size(%llu) error.", Buffer->GetSize());
                    else
                        Result = mThis->mConverPlatform->StreamBufferToRGB24(Buffer, mThis->mRgbImage);

                    if (Result.IsFail())
                        ConvertErrorMsg = Result.GetDetailDescription();
                }
                //if (OrgSize != mThis->mRgbImage.GetSize())
                //    ::PostMessage(mThis->mParent->GetSafeHwnd(), WM_REFRESHDISPLAYAREA, (WPARAM)lpParam, 0);
                mThis->mDisplayMutex.unlock();
                OutPutFrameNum++;
                ::PostMessage(mThis->mParent->GetSafeHwnd(), WM_DEVICEPICTUREREFRESH, (WPARAM)lpParam, 0);
                if (RefreshBakGround)
                {
                    if (IsWindow(mThis->mParent->GetSafeHwnd()))
                        mThis->mParent->PostMessage(WM_PAINT);
                    RefreshBakGround = false;
                }
            }

            if (!RunLastTime && TimeDiff > 1000.0 && OutPutFrameNum > 1)
            {
                Time_1S = CurTime;
                if (0.0 != mThis->mFrameRate)
                    OutPutFps = 1000.0*(OutPutFrameNum - 1) / (abs(CurTime - FpsTime));
                else
                    OutPutFps = 0.0;
                FpsTime = CurTime;
                OutPutFrameNum = 0;
                if (IsWindow(mThis->mDeviceStatusDlg->GetSafeHwnd()))
                {
                    mThis->mDeviceStatusDlg->RefreshStreamInfo(dynamic_cast<OcStreamImage*>(Buffer), OutPutFps);
                    ::PostMessage(mThis->mDeviceStatusDlg->GetSafeHwnd(), WM_PAINT, (WPARAM)lpParam, 0);
                }
            }

            Stream->QueueBuffer(Buffer);
            Buffer = NULL;
        }

        if (abs(CurTime - Time_100ms) > 100.0 || RunLastTime)
        {
            Time_100ms = CurTime;
            if (IsWindow(mThis->mDeviceStatusDlg->GetSafeHwnd()))
            {
                OutputDebugString(_T("[STATUS] DisplayThread: refreshing stream message and status bar\n"));
                mThis->mDeviceStatusDlg->RefreshStreamMessage(OutPutFps, ConvertErrorMsg);
                mThis->mMainDlg->PostMessage(WM_STREAMMSGREFRESH);
            }
            else
            {
                OutputDebugString(_T("[STATUS] DisplayThread: mDeviceStatusDlg window invalid\n"));
            }

            if (mThis->mCaptureCtrl.IsCapturing())
            {
                OutputDebugString(_T("[STATUS] DisplayThread: capturing in progress\n"));
                if (mThis->mCaptureCtrl.IsCaptureOver())
                    ::PostMessage(mThis->mParent->GetSafeHwnd(), WM_CAPTURESTOP, (WPARAM)lpParam, 0);
            }
        }

        Sleep(1);
    }

    OcGenICommand* StopCommand = mThis->mNodeMap->GetCommandReg("AcquisitionStop");
    if (StopCommand)
    {
        StopCommand->Execute();
    }

    SAFE_DELETE(PipeLine);

    mThis->mHandle = NULL;
    return 0;
}

void DlgPicDisplayCtrl::DrawPicture()
{
    mDisplayMutex.lock();
    CDC *pDC = mPictureItem->GetDC(); 

    OcImageMat PicDisplay;

    GetDisplayMat().ResizeTo(PicDisplay, OcSize(mDisplayRect.Width(), mDisplayRect.Height()), GetOcRect(mRgbImageROI));

    StretchDIBits(pDC->GetSafeHdc(), mItemPicDisplayStartPot.x, mItemPicDisplayStartPot.y, PicDisplay.GetWidth(), PicDisplay.GetHeight()
        , 0, 0, PicDisplay.GetWidth(), PicDisplay.GetHeight(), PicDisplay.GetImage(), &mBitInfo, DIB_RGB_COLORS, SRCCOPY);

    mPictureItem->ReleaseDC(pDC);
    mDisplayMutex.unlock();
}

void DlgPicDisplayCtrl::DrawPicture(CDC * dc)
{
    if (mConstOrgImage.IsEmpty() || mRgbImageROI.IsRectEmpty())
        return;

    mDisplayMutex.lock();
    
    OcImageMat PicDisplay;

    GetDisplayMat().ResizeTo(PicDisplay, OcSize(mDisplayRect.Width(), mDisplayRect.Height()), GetOcRect(mRgbImageROI));

    StretchDIBits(dc->GetSafeHdc(), mItemPicDisplayStartPot.x, mItemPicDisplayStartPot.y, PicDisplay.GetWidth(), PicDisplay.GetHeight()
        , 0, 0, PicDisplay.GetWidth(), PicDisplay.GetHeight(), PicDisplay.GetImage(), &mBitInfo, DIB_RGB_COLORS, SRCCOPY);
    
    mDisplayMutex.unlock();
}

bool DlgPicDisplayCtrl::Start()
{
    if (!mDevice)
        return false;

    OcResult Result;

    int64_t Width, Height, PixelFormat, PayloadSize;

    mNodeMap->GetIntegerRegValue("Width", Width);
    mNodeMap->GetIntegerRegValue("Height", Height);
    mNodeMap->GetEnumRegValue("PixelFormat", PixelFormat);
    mNodeMap->GetIntegerRegValue("PayloadSize", PayloadSize);
    Result = mNodeMap->GetLastResult();
    if (Result.IsFail())
        return false;

    OcGenICommand* Command = mNodeMap->GetCommandReg("AcquisitionStart");
    if (!Command)
        return false;
    Command = mNodeMap->GetCommandReg("AcquisitionStop");
    if (!Command)
        return false;

    if (!mDevice->IsStreamOpen())
    {
        OcDeviceInfo::OcDeviceType Type = mDevice->GetDeviceType();
        if (OcDeviceInfo::U3VDevice == Type)
        {
            OcU3VDevice* U3VDevice = dynamic_cast<OcU3VDevice*>(mDevice);
            if (!U3VDevice)
                return false;
            Result = U3VDevice->CreateAndOpenStream(0, mIniSetting->mCommunication.mCommParam.StreamBufferCnt);
            if (Result.IsOK())
                RefreshU3vStreamParam(dynamic_cast<OcU3VStream*>(U3VDevice->GetStream()));
        }
        else if (OcDeviceInfo::GigeDevice == Type)
        {
            OcGigeDevice* GigeDevice = dynamic_cast<OcGigeDevice*>(mDevice);
            if (!GigeDevice)
                return false;

            if (!mIniSetting)
                return false;

            Result = GigeDevice->CreateAndOpenStream(0, OcString(), 0, 0, mIniSetting->mCommunication.mCommParam.StreamBufferCnt);
            if (Result.IsOK())
                RefreshGigeStreamParam(dynamic_cast<OcGigeStream*>(GigeDevice->GetStream()));
        }
        else
        {
            return false;
        }
    }

    if (!mDevice->IsStreamOpen())
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Open Stream Error"));
        return false;
    }

    //mRgbImage = OcImageMat(OcSize((int32_t)Width, (int32_t)Height), OcImageMat::PIX_1BYTE, 3);
    mConstOrgImage = OcImageMat(OcSize((int32_t)Width, (int32_t)Height), OcImageMat::PIX_1BYTE, 3);

    CRect ImageRect = CRect(CPoint(), CSize((int)Width, (int)Height));
    
    if (IsSuitableZoom() 
        || mRgbImageROI.IsRectEmpty()
        || (ImageRect & mRgbImageROI) != mRgbImageROI)
        mRgbImageROI = ImageRect;

    mConverPlatform->SetConverParam(mIspParam);

    mCaptureCtrl.SetConver(mConverPlatform);

    CalcDisplayRect();

    OcGenICommand* StartCommand = mNodeMap->GetCommandReg("AcquisitionStart");
    if (!StartCommand)
    {
        mDevice->CloseAndFreeStream();
        return false;
    }

    Result = StartCommand->Execute();
    if (Result.IsFail())
    {
        mDevice->CloseAndFreeStream();
        CreateAttentionBox(_T("AcquisitionStart Error!"), _T("Open Stream Error"));
        return false;
    }
    //bool Done;
    //Result = StartCommand->IsDone(Done);
    //if (Result.IsFail() || !Done)
    //    return false;

    mStreamingFlg = true;
    mStartThread = true;
    mHandle = CreateThread(NULL, 0, DisplayThreadHandle, this, 0, NULL);

    //if (IsWindow(mParent->GetSafeHwnd()))
    //    mParent->PostMessage(WM_PAINT);

    return true;
}

bool DlgPicDisplayCtrl::Stop()
{
    if (!mDevice)
        return false;

    if (mCaptureCtrl.IsCapturingToDDR())
        CaptureStop();

    mStartThread = false;
    while (mHandle)
    {
        Sleep(100);
    }

    MSG msg;
    while (::PeekMessage(&msg, mParent->GetSafeHwnd(), WM_DEVICEPICTUREREFRESH, WM_DEVICEPICTUREREFRESH, PM_REMOVE));

    OcResult Rlt = mDevice->CloseAndFreeStream(0, &mLastStreamState);
    if (Rlt.IsOK())
        mMainDlg->PostMessage(WM_STOPSTREAMMSGREFRESH);
    
    mStreamingFlg = false;

    if (IsWindow(mParent->GetSafeHwnd()))
        mParent->PostMessage(WM_PAINT);

    return true;
}

bool DlgPicDisplayCtrl::IsStreaming()
{
    return mStreamingFlg;
}

bool DlgPicDisplayCtrl::SetFrameRate(double fps)
{
    mFrameRate = fps;
    return true;
}

void DlgPicDisplayCtrl::SetIniParam(MenuSettingDlg * Setting)
{
    mIniSetting = Setting;
}

void DlgPicDisplayCtrl::MouseWheel(POINT MousePt, int Step)
{
    if (mConstOrgImage.IsEmpty())
        return;

    mPictureItem->ScreenToClient(&MousePt);

    mDisplayMutex.lock();

    if (Step < 0)
        RefreshROI(mCurZoom / 1.1, &MousePt);
    else
        RefreshROI(mCurZoom * 1.1, &MousePt);

    RefreshDispalyArea();

    mDisplayMutex.unlock();

    ::PostMessage(mParent->GetSafeHwnd(), WM_PAINT, 0, 0);
}

void DlgPicDisplayCtrl::MoveROI(CPoint Offset)
{
    if (mConstOrgImage.IsEmpty())
        return;

    if (mConstOrgImage.GetRect() == GetOcRect(mRgbImageROI))
        return;

    if (Offset.x == 0 && Offset.y == 0)
        return;

    mMouseMovePt += Offset;

    CPoint NewLT;

    mDisplayMutex.lock();

    NewLT.x = mROILButton.left + (int)((double)mMouseMovePt.x / mCurZoom + 0.5);
    NewLT.y = mROILButton.top + (int)((double)mMouseMovePt.y / mCurZoom + 0.5);

    CRect NewROI(NewLT, mROILButton.Size());

    if (NewROI.left < 0)
    {
        NewROI.left = 0;
        NewROI.right = mROILButton.Width();
    }

    if (NewROI.right > mConstOrgImage.GetWidth())
    {
        NewROI.right = mConstOrgImage.GetWidth();
        NewROI.left = NewROI.right - mROILButton.Width();
    }

    if (NewROI.top < 0)
    {
        NewROI.top = 0;
        NewROI.bottom = mROILButton.Height();
    }

    if (NewROI.bottom > mConstOrgImage.GetHeight())
    {
        NewROI.bottom = mConstOrgImage.GetHeight();
        NewROI.top = NewROI.bottom - mROILButton.Height();
    }

    if (NewROI.TopLeft() != mRgbImageROI.TopLeft())
        ::PostMessage(mParent->GetSafeHwnd(), WM_PAINT, 0, 0);

    mRgbImageROI = NewROI;

    mDisplayMutex.unlock();
}

void DlgPicDisplayCtrl::MouseLButtonDown()
{
    mMouseMovePt = { 0,0 };
    mROILButton = mRgbImageROI;
}

bool DlgPicDisplayCtrl::IsZoomEffect()
{
    return !mConstOrgImage.IsEmpty();
}

bool DlgPicDisplayCtrl::IsSuitableZoom()
{
    return mCurZoom == mMinZoom;
}

void DlgPicDisplayCtrl::SetSuitableZoom()
{
    SetZoom(mMinZoom);
}

void DlgPicDisplayCtrl::SetZoom(double Zoom)
{
    CalcDisplayRect(Zoom);
    ::PostMessage(mParent->GetSafeHwnd(), WM_PAINT, 0, 0);
}

double DlgPicDisplayCtrl::GetZoom()
{
    return mCurZoom;
}

OcResult DlgPicDisplayCtrl::CaptureStart()
{
    OcResult Result = mCaptureCtrl.CaptureStart();
    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Capture Start Error"));

    mMainDlg->PostMessage(WM_STREAMMSGREFRESH);

    return Result;
}

OcResult DlgPicDisplayCtrl::CaptureStop()
{
    if (!mCaptureCtrl.IsCapturing())
        return OcResult::OK;

    mMainDlg->PostMessage(WM_STREAMMSGREFRESH);

    OcResult Result = mCaptureCtrl.CaptureStop();
    if (Result.IsFail())
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Capture Stop Error"));
        return Result;
    }

    Result = mCaptureCtrl.GetCapturingError();
    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Capturing Error"));

    return Result;
}

bool DlgPicDisplayCtrl::IsCapturing()
{
    return mCaptureCtrl.IsCapturing();
}

bool DlgPicDisplayCtrl::IsCaptureCardDevice()
{
    return mDevice->GetDeviceInfo()->IsCaptureCardDevice();
}

void DlgPicDisplayCtrl::GetCaptureMsg(CString & Msg)
{
    mCaptureCtrl.GetCaptureMsg(Msg);
}

OcResult DlgPicDisplayCtrl::CaptureOnce()
{
    mCaptureOnceEnable = true;
    return OcResult::OK;
}

void DlgPicDisplayCtrl::CaptureError()
{
    OcResult Result = mCaptureCtrl.GetCaptureOnceResult();

    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Capture Error"));

}

void DlgPicDisplayCtrl::RefreshGigeStreamParam(OcGigeStream* Stream)
{
    if (!mIniSetting)
        return;

    MenuSettingGigeStreamDlg::GigeStreamParam *Param = &mIniSetting->mGigeStream.mStreamParam;

    OcResult Result = Stream->SetPacketResendEnable(Param->PacketResendEnable);
    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Set Packet Resend Enable Error"), MB_OK | MB_ICONWARNING, false);

    Result = Stream->SetPacketResendTimeoutMs(Param->PacketResendTimeout);
    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Set Packet Resend Timeout Error"), MB_OK | MB_ICONWARNING, false);

    Result = Stream->SetRetrieveBufferMode((OcStream::RetrieveBufferMode)Param->RetrieveBufferMode);
    if (Result.IsFail() && Param->RetrieveBufferMode != 0)
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Set Retrieve Buffer Mode Error"), MB_OK | MB_ICONWARNING, false);
}

void DlgPicDisplayCtrl::RefreshU3vStreamParam(OcU3VStream * Stream)
{
    if (!mIniSetting)
        return;

    MenuSettingU3vStreamDlg::U3vStreamParam *Param = &mIniSetting->mU3vStream.mStreamParam;

    OcResult Result = Stream->SetRetrieveBufferMode((OcStream::RetrieveBufferMode)Param->RetrieveBufferMode);
    if (Result.IsFail() && Param->RetrieveBufferMode != 0)
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Set Retrieve Buffer Mode Error"), MB_OK | MB_ICONWARNING, false);
}

void DlgPicDisplayCtrl::RefreshZoom()
{
    mPictureItem->GetClientRect(mItemEffectRect);
    mItemEffectRect.InflateRect(-2, -2, -2, -2);

    if (!mConstOrgImage.IsEmpty())
    {
        double WidthZoom = (double)mItemEffectRect.Width() / mConstOrgImage.GetWidth();
        double HeightZoom = (double)mItemEffectRect.Height() / mConstOrgImage.GetHeight();

        mMinZoom = min(WidthZoom, HeightZoom);

        if (mRgbImageROI.Width() == mConstOrgImage.GetWidth() && mRgbImageROI.Height() == mConstOrgImage.GetHeight())
            mCurZoom = mMinZoom;
    }
    else
    {
        mMinZoom = 0;
        mCurZoom = 0;
    }

    mMaxZoom = min((double)mItemEffectRect.Width(), (double)mItemEffectRect.Height());
}

void DlgPicDisplayCtrl::RefreshROI(double NewZoom, POINT *MousePt)
{
    if (NewZoom < mMinZoom)
        NewZoom = mMinZoom;
    else if (NewZoom > mMaxZoom)
        NewZoom = mMaxZoom;

    if (NewZoom == mMinZoom)
    {
        mRgbImageROI = GetCRect(mConstOrgImage.GetRect());
        mCurZoom = NewZoom;
        return;
    }

    CRect ItemRect;
    mPictureItem->GetClientRect(ItemRect);

    POINT Pt;
    if (MousePt)
        Pt = *MousePt;
    else
        Pt = mItemEffectRect.CenterPoint();

    double fPtX = (double)Pt.x / ItemRect.Width();
    double fPtY = (double)Pt.y / ItemRect.Height();

    CRect CurROI = mRgbImageROI;

    double FixPtX, FixPtY;
    FixPtX = fPtX*CurROI.Width() + CurROI.left;
    FixPtY = fPtY*CurROI.Height() + CurROI.top;

    OcSize NewSize;
    NewSize.Width = (int)((double)mItemEffectRect.Width() / NewZoom + 0.5);
    if (NewSize.Width > mConstOrgImage.GetWidth())
        NewSize.Width = mConstOrgImage.GetWidth();
    else if (NewSize.Width <= 0)
        NewSize.Width = 1;

    NewSize.Height = (int)((double)mItemEffectRect.Height() / NewZoom + 0.5);
    if (NewSize.Height > mConstOrgImage.GetHeight())
        NewSize.Height = mConstOrgImage.GetHeight();
    else if (NewSize.Height <= 0)
        NewSize.Height = 1;

    OcPoint NewLeftTop;
    if (mCurZoom != NewZoom)
    {
        NewLeftTop.x = (int)(mCurZoom*((double)CurROI.left - FixPtX) / NewZoom + 0.5 + FixPtX);
        NewLeftTop.y = (int)(mCurZoom*((double)CurROI.top - FixPtY) / NewZoom + 0.5 + FixPtY);
    }
    else
    {
        NewLeftTop.x = (int)(FixPtX - (double)mItemEffectRect.Width()/2/ mCurZoom + 0.5);
        NewLeftTop.y = (int)(FixPtY - (double)mItemEffectRect.Height()/2/ mCurZoom + 0.5);
    }

    if (NewLeftTop.x < 0)
        NewLeftTop.x = 0;
    else if (NewLeftTop.x >= mConstOrgImage.GetWidth())
        NewLeftTop.x = mConstOrgImage.GetWidth() - 1;

    if (NewLeftTop.y < 0)
        NewLeftTop.y = 0;
    else if (NewLeftTop.y >= mConstOrgImage.GetHeight())
        NewLeftTop.y = mConstOrgImage.GetHeight() - 1;

    OcRect NewROI(NewLeftTop, NewSize);
    if (NewROI.Right > mConstOrgImage.GetWidth())
    {
        NewROI.Right = mConstOrgImage.GetWidth();
        NewROI.Left = NewROI.Right - NewSize.Width;
    }

    if (NewROI.Bottom > mConstOrgImage.GetHeight())
    {
        NewROI.Bottom = mConstOrgImage.GetHeight();
        NewROI.Top = NewROI.Bottom - NewSize.Height;
    }

    mRgbImageROI = GetCRect(NewROI);

    mCurZoom = NewZoom;
}

void DlgPicDisplayCtrl::RefreshDispalyArea()
{
    CRect CurROI = mRgbImageROI;
    double ROIRatio = (double)CurROI.Width() / (double)CurROI.Height();

    int Height, Width;

    if (ROIRatio*mItemEffectRect.Height() > (double)mItemEffectRect.Width())
    {
        Width = mItemEffectRect.Width() / 4 * 4;
        Height = (int)(((double)Width / ROIRatio) + 0.5);
        if (Height < 1)
            Height = 1;
        mItemPicDisplayStartPot.x = mItemEffectRect.left;
        mItemPicDisplayStartPot.y = mItemEffectRect.top + (mItemEffectRect.Height() - Height) / 2;
    }
    else
    {
        Height = mItemEffectRect.Height();
        Width = (int)(((double)Height * ROIRatio) + 0.5);
        Width = Width / 4 * 4;
        if (Width < 1)
            Width = 1;
        mItemPicDisplayStartPot.x = mItemEffectRect.left + (mItemEffectRect.Width() - Width) / 2;
        mItemPicDisplayStartPot.y = mItemEffectRect.top;
    }

    mBitInfo.bmiHeader.biWidth = Width;
    mBitInfo.bmiHeader.biHeight = -Height;

    mDisplayRect = CRect(CPoint(), CSize(Width, Height));
}

OcImageMat DlgPicDisplayCtrl::GetDisplayMat()
{
    if (mRgbImage.GetSize() == mConstOrgImage.GetSize())
        return mRgbImage;

    mConstOrgImage.setTo(0);
    mRgbImage.CopyToDstRoi(mConstOrgImage);

    return mConstOrgImage;
}

