// DeviceCaptureDlg.cpp : ʵ���ļ�
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceCaptureDlg.h"
#include "afxdialogex.h"
#include "DeviceSelectDlg.h"
#include "OcStreamImage.h"
#include "ProgressDlg.h"

DeviceCaptureControl::DeviceCaptureControl()
{
    //WCHAR SysPath[_MAX_PATH];
    //GetModuleFileName(NULL, SysPath, sizeof(SysPath));
    //mFilePath = SysPath;
    //mFilePath = mFilePath.Left(mFilePath.ReverseFind('\\'));

    WCHAR UserName[256];
    DWORD Len;
    GetUserName(UserName, &Len);

    OcString Temp = OcString("C:\\Users\\") + UserName + "\\Pictures\\OCT_Captures\\";
    mFilePath = Temp.GetWchar();

    mImageFormat = DeviceCaptureControl::BMP;
    mCaptureType = DeviceCaptureControl::IntervalTime;

    mIntervalFrameNum = 10;
    mIntervalTimeMs = 1000;
    mCaptureDDRFrameNum = 10;

    mCurState = DeviceCaptureControl::Stop;

    QueryPerformanceFrequency(&mFreq);

    std::vector<CaptureParam>().swap(mDDRBufferList);

    mConver = NULL;
}

DeviceCaptureControl::~DeviceCaptureControl()
{
    CaptureStop();
    SAFE_DELETE(mConver);
}

OcResult DeviceCaptureControl::SetConver(OcImageConverPlatform * Conver)
{
    OcImageConverPlatform * NewConver = Conver->Clone();
    if (!NewConver)
        return OcResult(OcResult::FAIL, "Clone conver error.");

    SAFE_DELETE(mConver);
    mConver = NewConver;

    return OcResult::OK;
}

OcResult DeviceCaptureControl::CaptureStart()
{
    if (DeviceCaptureControl::Stop != mCurState)
        return OcResult(OcResult::FAIL, "Is already capturing.");

    CaptureIni();

    mHaveCaptureNum = 0;
    mLastCaptureTime = 0;
    mLastCaptureBlockID = 0;
    mCaptureFileSize = 0;

    mCapturingResult = OcResult::OK;
    mCaptureOver = false;

    mCurState = DeviceCaptureControl::Capturing;

    CString msg;
    msg.Format(_T("[CAPTURE] CaptureStart: Type=%d, IntervalFrame=%u, IntervalTimeMs=%u, DDRFrameNum=%u, Path=%s\n"),
        mCaptureType, mIntervalFrameNum, mIntervalTimeMs, mCaptureDDRFrameNum, mFilePath);
    OutputDebugString(msg);

    return OcResult::OK;
}

OcResult DeviceCaptureControl::CaptureStop()
{

    if (DeviceCaptureControl::Stop == mCurState)
        return OcResult::OK;

    mStateMutex.lock();

    OcResult Result = OcResult::OK;

    CString msg;
    msg.Format(_T("[CAPTURE] CaptureStop: DDR buffer count=%llu, total captured=%llu\n"), (uint64_t)mDDRBufferList.size(), mHaveCaptureNum);
    OutputDebugString(msg);

    if (mDDRBufferList.size())
    {
        ProgressDlg *ProDlg = new ProgressDlg(_T("Save Buffer To HDD"), (uint32_t)mDDRBufferList.size());
        ProDlg->Create(IDD_DIALOG_PROGRESS);
        ProDlg->ShowWindow(SW_SHOWNORMAL);
        mCurState = DeviceCaptureControl::SaveFile;
        for (size_t i = 0; i < mDDRBufferList.size(); i++)
        {
            if (DeviceCaptureControl::BMP == mImageFormat
                || DeviceCaptureControl::JPEG == mImageFormat)
                Result = SaveRGB(mDDRBufferList[i].Buffer, mDDRBufferList[i].FileName);
            else if (DeviceCaptureControl::Raw == mImageFormat)
                Result = SaveRaw(mDDRBufferList[i].Buffer, mDDRBufferList[i].FileName);
            else
                Result = OcResult(OcResult::FAIL, "Unknow image format.");

            if (Result.IsFail())
                break;
            ProDlg->SetCurPos((uint32_t)i+1);
        }
        ProDlg->CloseDlg();
        SAFE_DELETE(ProDlg);

        for (size_t i = 0; i < mDDRBufferList.size(); i++)
        {
            OcStreamBuffer::ReleaseBuffer(mDDRBufferList[i].Buffer);
        }

        std::vector<CaptureParam>().swap(mDDRBufferList);
    }

    msg.Format(_T("[CAPTURE] CaptureStop: finished, total saved=%llu, file size=%.2f MB\n"), mHaveCaptureNum, (double)mCaptureFileSize / 1024.0 / 1024.0);
    OutputDebugString(msg);

    mCurState = DeviceCaptureControl::Stop;
    mStateMutex.unlock();
    return Result;
}

bool DeviceCaptureControl::IsCapturing()
{
    return DeviceCaptureControl::Stop != mCurState;
}

bool DeviceCaptureControl::IsCapturingToDDR()
{
    return IsCapturing() && DeviceCaptureControl::CaptureToDDR == mCaptureType;
}

bool DeviceCaptureControl::IsCaptureOver()
{
    if (mCapturingResult.IsFail())
        return true;

    return mCaptureOver;
}

OcResult DeviceCaptureControl::GetCapturingError()
{
    return mCapturingResult;
}

void DeviceCaptureControl::Capture(OcStreamBuffer * Buffer)
{
    if (mCapturingResult.IsFail())
    {
        OutputDebugString(_T("[CAPTURE] Capture: skipped - capturing result already failed\n"));
        return;
    }

    if (mCaptureOver)
    {
        OutputDebugString(_T("[CAPTURE] Capture: skipped - capture over\n"));
        return;
    }

    if (!mStateMutex.try_lock())
    {
        OutputDebugString(_T("[CAPTURE] Capture: skipped - mutex lock failed\n"));
        return;
    }

    if (DeviceCaptureControl::Capturing != mCurState)
    {
        OutputDebugString(_T("[CAPTURE] Capture: skipped - not in Capturing state\n"));
        mStateMutex.unlock();
        return ;
    }

    OcStreamImage *Image = dynamic_cast<OcStreamImage*>(Buffer);
    if (!Image)
    {
        mStateMutex.unlock();
        mCapturingResult = OcResult(OcResult::FAIL, "Capture buffer type is not Image.");
        OutputDebugString(_T("[CAPTURE] Capture: failed - buffer type is not Image\n"));
        return;
    }

    if (!IsNeedCapture(Image))
    {
        OutputDebugString(_T("[CAPTURE] Capture: skipped - IsNeedCapture returned false\n"));
        mStateMutex.unlock();
        return ;
    }

    CaptureParam Param;

    Param.FileName = GetFileName(Image);
    CString Temp;
    Temp.Format(_T("%llu"), mHaveCaptureNum + 1);
    Param.FileName += Temp;
    Param.FileName += mFileSuffix;
    Param.Buffer = Image;

    CString msg;
    msg.Format(_T("[CAPTURE] Capture: will save image, Type=%d, FileName=%s\n"), mCaptureType, Param.FileName);
    OutputDebugString(msg);

    if (DeviceCaptureControl::CaptureToDDR == mCaptureType)
    {
        mCapturingResult = SaveBufferToDDR(Param);
        if (mCapturingResult.IsFail())
        {
            msg.Format(_T("[CAPTURE] Capture: SaveBufferToDDR failed - %s\n"), mCapturingResult.GetDetailDescription().GetWchar());
            OutputDebugString(msg);
            mStateMutex.unlock();
            return;
        }

        mHaveCaptureNum++;
        msg.Format(_T("[CAPTURE] Capture: saved to DDR, count=%llu/%u\n"), mHaveCaptureNum, mCaptureDDRFrameNum);
        OutputDebugString(msg);
        if (mHaveCaptureNum >= mCaptureDDRFrameNum)
            mCaptureOver = true;
    }
    else
    {
        mCapturingResult = SaveBufferToHDD(Param);
        if (mCapturingResult.IsFail())
        {
            msg.Format(_T("[CAPTURE] Capture: SaveBufferToHDD failed - %s\n"), mCapturingResult.GetDetailDescription().GetWchar());
            OutputDebugString(msg);
            mStateMutex.unlock();
            return;
        }

        mHaveCaptureNum++;
        msg.Format(_T("[CAPTURE] Capture: saved to HDD, count=%llu\n"), mHaveCaptureNum);
        OutputDebugString(msg);
    }

    mStateMutex.unlock();
}

void DeviceCaptureControl::GetCaptureMsg(CString & Msg)
{
    Msg.Format(_T("Capture %d Image    %.02f MB    "), mHaveCaptureNum, (double)mCaptureFileSize / 1024.0 / 1024.0);

    CString Temp;

    Temp.Format(_T("Image format: "));
    Msg += Temp;

    if (DeviceCaptureControl::BMP == mImageFormat)
        Temp.Format(_T("BMP\r\n"));
    else if (DeviceCaptureControl::JPEG == mImageFormat)
        Temp.Format(_T("JPEG\r\n"));
    else if (DeviceCaptureControl::Raw == mImageFormat)
        Temp.Format(_T("RAW\r\n"));
    else
        Temp = "";

    Msg += Temp;


    Temp.Format(_T("Save path: %s\r\n"), mFilePath);

    Msg += Temp;

    if (DeviceCaptureControl::IntervalFrames == mCaptureType)
        Temp.Format(_T("Capture one image every %d frames."), mIntervalFrameNum);
    else if (DeviceCaptureControl::IntervalTime == mCaptureType)
        Temp.Format(_T("Capture one image every %d ms."), mIntervalTimeMs);
    else if (DeviceCaptureControl::CaptureToDDR == mCaptureType)
        Temp.Format(_T("Capture %d images to DDR, then save to HDD(Limit by memory size)."), mCaptureDDRFrameNum);
    else if (DeviceCaptureControl::CaptureToHDD == mCaptureType)
        Temp.Format(_T("Capture images to HDD(Limit by CPU and HDD write speed)."));
    else
        Temp = "";

    Msg += Temp;
}

OcResult DeviceCaptureControl::CaptureOneFrame(OcStreamBuffer * Buffer)
{
    OcStreamImage * Image = dynamic_cast<OcStreamImage*>(Buffer);
    if (!Image)
        OcResult(OcResult::FAIL, "Capture buffer type is not Image.");

    CaptureIni();

    CaptureParam Param;
    Param.FileName = GetFileName(Image);
    Param.FileName += _T("CaptureOnce");
    Param.FileName += mFileSuffix;
    Param.Buffer = Image;

    mStateMutex.lock();

    mCaptureOnceResult = SaveBufferToHDD(Param);

    mStateMutex.unlock();

    return mCaptureOnceResult;
}

OcResult DeviceCaptureControl::GetCaptureOnceResult()
{
    return mCaptureOnceResult;
}

void DeviceCaptureControl::CaptureIni()
{
    if (!PathIsDirectoryW(mFilePath))
    {
        SHCreateDirectory(NULL, mFilePath);
    }

    if (DeviceCaptureControl::BMP == mImageFormat)
    {
        mFileNameHeader = _T("Image_bmp_");
        mFileSuffix = _T(".bmp");
    }
    else if (DeviceCaptureControl::JPEG == mImageFormat)
    {
        mFileNameHeader = _T("Image_jpeg_");
        mFileSuffix = _T(".jpeg");
    }
    else if (DeviceCaptureControl::Raw == mImageFormat)
    {
        mFileNameHeader = _T("Image_raw_");
        mFileSuffix = _T(".raw");
    }
    else
    {
        mFileNameHeader = _T("UnknowType_");
        mFileSuffix = _T("");
    }
}

bool DeviceCaptureControl::IsNeedCapture(OcStreamImage *Image)
{
    if (DeviceCaptureControl::CaptureToHDD == mCaptureType)
    {
        OutputDebugString(_T("[CAPTURE] IsNeedCapture: CaptureToHDD = true\n"));
        return true;
    }
    else if (DeviceCaptureControl::CaptureToDDR == mCaptureType)
    {
        if (mHaveCaptureNum < (uint64_t)mCaptureDDRFrameNum)
        {
            OutputDebugString(_T("[CAPTURE] IsNeedCapture: CaptureToDDR = true\n"));
            return true;
        }
        else
        {
            OutputDebugString(_T("[CAPTURE] IsNeedCapture: CaptureToDDR = false (DDR full)\n"));
            return false;
        }
    }
    else if (DeviceCaptureControl::IntervalTime == mCaptureType)
    {
        LARGE_INTEGER CurTime;
        QueryPerformanceCounter(&CurTime);
        int64_t TimeMs = (int64_t)1000 * CurTime.QuadPart / mFreq.QuadPart;
        int64_t diff = abs(TimeMs - mLastCaptureTime);
        CString msg;
        msg.Format(_T("[CAPTURE] IsNeedCapture: IntervalTime, diff=%lld, threshold=%u, last=%lld, cur=%lld\n"),
            diff, mIntervalTimeMs, mLastCaptureTime, TimeMs);
        OutputDebugString(msg);
        if (diff >= (int64_t)mIntervalTimeMs)
        {
            mLastCaptureTime = TimeMs;
            return true;
        }
        else
            return false;
    }
    else if (DeviceCaptureControl::IntervalFrames == mCaptureType)
    {
        uint64_t blockId = Image->GetBlockID();
        uint64_t diff = (0 == mLastCaptureBlockID) ? mIntervalFrameNum : (blockId - mLastCaptureBlockID);
        CString msg;
        msg.Format(_T("[CAPTURE] IsNeedCapture: IntervalFrames, lastBlockID=%llu, curBlockID=%llu, diff=%llu, threshold=%u\n"),
            mLastCaptureBlockID, blockId, diff, mIntervalFrameNum);
        OutputDebugString(msg);
        if (0 == mLastCaptureBlockID || diff >= (uint64_t)mIntervalFrameNum)
        {
            mLastCaptureBlockID = blockId;
            return true;
        }
        else
            return false;
    }
    else
    {
        OutputDebugString(_T("[CAPTURE] IsNeedCapture: unknown type = false\n"));
        return false;
    }
}

CString DeviceCaptureControl::GetFileName(OcStreamImage *Image)
{
    CString FileName = mFilePath + mFileNameHeader;
    CString Temp;

    SYSTEMTIME tm;
    GetLocalTime(&tm);

    Temp.Format(_T("%04d%02d%02d"), tm.wYear, tm.wMonth, tm.wDay);
    FileName += Temp;

    Temp.Format(_T("%02d%02d%02d%03d_"), tm.wHour, tm.wMinute, tm.wSecond, tm.wMilliseconds);
    FileName += Temp;

    Temp.Format(_T("BlockID%llu_%d_%d_"), Image->GetBlockID(), Image->GetWidth(), Image->GetHeight());
    FileName += Temp;

    return FileName;
}

OcResult DeviceCaptureControl::SaveBufferToDDR(CaptureParam & Param)
{
    Param.Buffer = Param.Buffer->Clone();
    
    mDDRBufferList.push_back(Param);
    
    return OcResult::OK;
}

OcResult DeviceCaptureControl::SaveBufferToHDD(CaptureParam & Param)
{
    if (DeviceCaptureControl::BMP == mImageFormat
        || DeviceCaptureControl::JPEG == mImageFormat)
    {
        return SaveRGB(Param.Buffer, Param.FileName);
    }
    else if (DeviceCaptureControl::Raw == mImageFormat)
    {
        return SaveRaw(Param.Buffer, Param.FileName);
    }
    else
        return OcResult(OcResult::FAIL, "Unknow cpature type.");
}

OcResult DeviceCaptureControl::SaveRGB(OcStreamBuffer *Buffer, CString & FileName)
{
    OcImageMat RgbImage;
    OcResult Result = mConver->StreamBufferToRGB24(Buffer, RgbImage);
    if (Result.IsFail())
    {
        OutputDebugString(_T("[CAPTURE] SaveRGB: StreamBufferToRGB24 failed\n"));
        return Result;
    }

    OcString Str = FileName.GetString();

    Result = RgbImage.SaveTo(Str);
    if (Result.IsFail())
    {
        CString msg;
        msg.Format(_T("[CAPTURE] SaveRGB: SaveTo failed - %s, file=%s\n"), Result.GetDetailDescription().GetWchar(), FileName.GetString());
        OutputDebugString(msg);
        return Result;
    }

    mCaptureFileSize += GetFileSize(FileName);

    CString msg;
    msg.Format(_T("[CAPTURE] SaveRGB: SUCCESS, file=%s, size=%llu\n"), FileName.GetString(), GetFileSize(FileName));
    OutputDebugString(msg);

    return OcResult::OK;
}

OcResult DeviceCaptureControl::SaveRaw(OcStreamBuffer * Buffer, CString & FileName)
{
    CFile File;
    if (!File.Open(FileName, CFile::modeWrite | CFile::modeCreate))
    {
        CString msg;
        msg.Format(_T("[CAPTURE] SaveRaw: Open file failed, file=%s\n"), FileName.GetString());
        OutputDebugString(msg);
        return OcResult(OcResult::FAIL, "Open file error, file name = %s.", FileName.GetString());
    }

    File.Write(Buffer->GetPayloadData(), (UINT)Buffer->GetSize());
    File.Close();

    mCaptureFileSize += GetFileSize(FileName);

    CString msg;
    msg.Format(_T("[CAPTURE] SaveRaw: SUCCESS, file=%s, size=%llu\n"), FileName.GetString(), GetFileSize(FileName));
    OutputDebugString(msg);

    return OcResult::OK;
}

uint64_t DeviceCaptureControl::GetFileSize(CString & FileName)
{
    CFile File;
    uint64_t size = 0;

    if (File.Open(FileName, CFile::modeRead))
    {
        size = File.GetLength();
        File.Close();
    }

    return size;
}





// DeviceCaptureDlg �Ի���

IMPLEMENT_DYNAMIC(DeviceCaptureDlg, CDialog)

DeviceCaptureDlg::DeviceCaptureDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_CONTROL_CAPTURE, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mDevSelDlg = NULL;
}

DeviceCaptureDlg::~DeviceCaptureDlg()
{
    SAFE_DELETE(mDevSelDlg);
}

void DeviceCaptureDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_COMBO_CONTROLCAPTURE_FORMAT, mImageTypeBox);
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DeviceCaptureDlg, CDialog)
    ON_WM_PAINT()
    ON_MESSAGE(WM_DEVICEDISCONNECT, &DeviceCaptureDlg::OnDevicedisconnect)
    ON_BN_CLICKED(IDC_BUTTON_CONTROLCAPTURE_LOCALPATH, &DeviceCaptureDlg::OnBnClickedButtonControlcaptureLocalpath)
    ON_BN_CLICKED(IDC_RADIO_CONTROLCAPTURE_ONEBYFRAME, &DeviceCaptureDlg::OnBnClickedRadioControlcaptureOnebyframe)
    ON_BN_CLICKED(IDC_RADIO_CONTROLCAPTURE_ONEBYTIME, &DeviceCaptureDlg::OnBnClickedRadioControlcaptureOnebytime)
    ON_BN_CLICKED(IDC_RADIO_CONTROLCAPTURE_INDDR, &DeviceCaptureDlg::OnBnClickedRadioControlcaptureInddr)
    ON_BN_CLICKED(IDC_RADIO_CONTRLCAPTURE_TOHDD, &DeviceCaptureDlg::OnBnClickedRadioContrlcaptureTohdd)
    ON_BN_CLICKED(IDOK, &DeviceCaptureDlg::OnBnClickedOk)
    ON_EN_KILLFOCUS(IDC_EDIT_CONTROLCAPTURE_FRAMECNT, &DeviceCaptureDlg::OnEnKillfocusEditControlcaptureFramecnt)
    ON_EN_KILLFOCUS(IDC_EDIT_CONTROLCAPTURE_ONEBYTIME, &DeviceCaptureDlg::OnEnKillfocusEditControlcaptureOnebytime)
    ON_EN_KILLFOCUS(IDC_EDIT_CONTROLCAPTURE_INDDR, &DeviceCaptureDlg::OnEnKillfocusEditControlcaptureInddr)
END_MESSAGE_MAP()


// DeviceCaptureDlg ��Ϣ��������


BOOL DeviceCaptureDlg::OnInitDialog()
{
    __super::OnInitDialog();

    // TODO:  �ڴ����Ӷ���ĳ�ʼ��
    SetIcon(m_hIcon, TRUE);            // ���ô�ͼ��
    SetIcon(m_hIcon, FALSE);        // ����Сͼ��

    mDevSelDlg = DeviceSelectDlg::CreateDeviceSelDlg(this, DeviceSelectDlg::NoCareStream);
    if (!mDevSelDlg)
    {
        PostMessage(WM_CLOSE);
        return TRUE;
    }

    if (!mDevSelDlg->mSelectWindow.DisCtrl)
    {
        CreateAttentionBox(_T("Get capture option param error."));
        PostMessage(WM_CLOSE);
        return TRUE;
    }

    mDeviceCapCtrl = &mDevSelDlg->mSelectWindow.DisCtrl->mCaptureCtrl;

    if (mDeviceCapCtrl->IsCapturing())
    {
        CreateAttentionBox(_T("It's capturing now, please stop capturing first."));
        PostMessage(WM_CLOSE);
        return TRUE;
    }

    SetWindowText(_T("Capture Option") + mDevSelDlg->GetTitle());

    SetDlgItemText(IDC_EDIT_CONTROLCAPTURE_LOCALPATH, mDeviceCapCtrl->mFilePath);

    mImageTypeBox.ResetContent();
    mImageTypeBox.InsertString(0, _T("Converted bitmap by camera-side raw data (BMP)"));
    mImageTypeBox.InsertString(1, _T("Converted jpeg by camera-side raw data (JPEG)"));
    mImageTypeBox.InsertString(2, _T("Camera-side raw data (RAW)"));
    mImageTypeBox.SetCurSel(mDeviceCapCtrl->mImageFormat);

    mCptureType = mDeviceCapCtrl->mCaptureType;

    ((CButton*)GetDlgItem(IDC_RADIO_CONTROLCAPTURE_ONEBYFRAME))->SetCheck(mCptureType == DeviceCaptureControl::IntervalFrames);
    SetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_FRAMECNT, mDeviceCapCtrl->mIntervalFrameNum);

    ((CButton*)GetDlgItem(IDC_RADIO_CONTROLCAPTURE_ONEBYTIME))->SetCheck(mCptureType == DeviceCaptureControl::IntervalTime);
    SetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_ONEBYTIME, mDeviceCapCtrl->mIntervalTimeMs);

    ((CButton*)GetDlgItem(IDC_RADIO_CONTROLCAPTURE_INDDR))->SetCheck(mCptureType == DeviceCaptureControl::CaptureToDDR);
    SetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_INDDR, mDeviceCapCtrl->mCaptureDDRFrameNum);

    ((CButton*)GetDlgItem(IDC_RADIO_CONTRLCAPTURE_TOHDD))->SetCheck(mCptureType == DeviceCaptureControl::CaptureToHDD);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // �쳣: OCX ����ҳӦ���� FALSE
}


void DeviceCaptureDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: �ڴ˴�������Ϣ�����������
                       // ��Ϊ��ͼ��Ϣ���� __super::OnPaint()

    GetDlgItem(IDC_EDIT_CONTROLCAPTURE_FRAMECNT)->EnableWindow(mCptureType == DeviceCaptureControl::IntervalFrames);
    GetDlgItem(IDC_EDIT_CONTROLCAPTURE_ONEBYTIME)->EnableWindow(mCptureType == DeviceCaptureControl::IntervalTime);
    GetDlgItem(IDC_EDIT_CONTROLCAPTURE_INDDR)->EnableWindow(mCptureType == DeviceCaptureControl::CaptureToDDR);

}

afx_msg LRESULT DeviceCaptureDlg::OnDevicedisconnect(WPARAM wParam, LPARAM lParam)
{
    CloseAllAttentiongDlg();
    PostMessage(WM_CLOSE);
    return 0;
}


void DeviceCaptureDlg::OnBnClickedButtonControlcaptureLocalpath()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    BROWSEINFO bi;
    TCHAR Buffer[MAX_PATH] = { 0 };
    //��ʼ����ڲ���bi��ʼ
    bi.hwndOwner = NULL;
    bi.pidlRoot = NULL;
    bi.pszDisplayName = Buffer;//�˲�����ΪNULL������ʾ�Ի���
    bi.lpszTitle = _T("Project Path");
    bi.ulFlags = BIF_EDITBOX;//�����ļ�
    bi.lpfn = NULL;
    bi.iImage = IDR_MAINFRAME;


    LPITEMIDLIST pIDList = SHBrowseForFolder(&bi);//������ʾѡ��Ի���
    if (pIDList)
    {
        SHGetPathFromIDList(pIDList, Buffer);//ȡ���ļ���·����Buffer��

        CString Path = Buffer;
        if (Path[Path.GetLength() - 1] != L'\\')
            Path += _T("\\");
        
        SetDlgItemText(IDC_EDIT_CONTROLCAPTURE_LOCALPATH, Path);
    }
}


void DeviceCaptureDlg::OnBnClickedRadioControlcaptureOnebyframe()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    mCptureType = DeviceCaptureControl::IntervalFrames;
    Invalidate(0);
}


void DeviceCaptureDlg::OnBnClickedRadioControlcaptureOnebytime()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    mCptureType = DeviceCaptureControl::IntervalTime;
    Invalidate(0);
}


void DeviceCaptureDlg::OnBnClickedRadioControlcaptureInddr()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    mCptureType = DeviceCaptureControl::CaptureToDDR;
    Invalidate(0);
}


void DeviceCaptureDlg::OnBnClickedRadioContrlcaptureTohdd()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    mCptureType = DeviceCaptureControl::CaptureToHDD;
    Invalidate(0);
}


void DeviceCaptureDlg::OnBnClickedOk()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    uint32_t IntervalFrameNum = GetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_FRAMECNT);
    uint32_t IntervalTimeMs = GetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_ONEBYTIME);
    uint32_t CaptureDDRFrameNum = GetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_INDDR);

    if (!IntervalFrameNum || !IntervalTimeMs || !CaptureDDRFrameNum)
    {
        return;
    }

    GetDlgItemText(IDC_EDIT_CONTROLCAPTURE_LOCALPATH, mDeviceCapCtrl->mFilePath);

    mDeviceCapCtrl->mImageFormat = (DeviceCaptureControl::ImageFormat)mImageTypeBox.GetCurSel();

    mDeviceCapCtrl->mCaptureType = mCptureType;

    mDeviceCapCtrl->mIntervalFrameNum = IntervalFrameNum;
    mDeviceCapCtrl->mIntervalTimeMs = IntervalTimeMs;
    mDeviceCapCtrl->mCaptureDDRFrameNum = CaptureDDRFrameNum;

    OnOK();
}


void DeviceCaptureDlg::OnEnKillfocusEditControlcaptureFramecnt()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    if (0 == GetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_FRAMECNT))
    {
        CreateAttentionBox(_T("Input parameter is 0, not acceptable."));
        SetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_FRAMECNT, mDeviceCapCtrl->mIntervalFrameNum);
    }
}


void DeviceCaptureDlg::OnEnKillfocusEditControlcaptureOnebytime()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    if (0 == GetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_ONEBYTIME))
    {
        CreateAttentionBox(_T("Input parameter is 0, not acceptable."));
        SetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_ONEBYTIME, mDeviceCapCtrl->mIntervalTimeMs);
    }
}


void DeviceCaptureDlg::OnEnKillfocusEditControlcaptureInddr()
{
    // TODO: �ڴ����ӿؼ�֪ͨ�����������
    if (0 == GetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_INDDR))
    {
        CreateAttentionBox(_T("Input parameter is 0, not acceptable."));
        SetDlgItemInt(IDC_EDIT_CONTROLCAPTURE_INDDR, mDeviceCapCtrl->mCaptureDDRFrameNum);
    }
}
