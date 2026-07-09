// FileTransferDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "FileTransferDlg.h"
#include "afxdialogex.h"
#include "CaptureCardCtrlDlg.h"

// FileTransferDlg 对话框

IMPLEMENT_DYNAMIC(FileTransferDlg, CDialog)

FileTransferDlg::FileTransferDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_FILE_TRANSFER, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mGenIFile = NULL;
    mHandle = NULL;
    mDeviceSelDlg = NULL;
    mCardDlg = NULL;
    mOpenMode = OcGenIFile::Read;
}

FileTransferDlg::FileTransferDlg(CaptureCardCtrlDlg * CardDlg)
    : FileTransferDlg(CardDlg->GetParent())
{
    mCardDlg = CardDlg;
}

FileTransferDlg::~FileTransferDlg()
{
    SAFE_DELETE(mGenIFile);
    SAFE_DELETE(mDeviceSelDlg);
}

void FileTransferDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_COMBO_FILESEL, mFileList);
    DDX_Control(pDX, IDC_BUTTON_FILEUPLOAD, mFileUpLoadButton);
    DDX_Control(pDX, IDC_BUTTON_FILEDOWNLOAD, mFileDownLoadButton);
    DDX_Control(pDX, IDC_PROGRESS_FILETRAN, mFileControlProgress);
    DDX_Control(pDX, IDC_STATIC_FILETRANCNT, mFileProgressCounter);
    CDialog::DoDataExchange(pDX);
}

void FileTransferDlg::RefreshProgressState(void)
{
    CString CounterTxt;
    uint64_t FileSize, CurTransferSize;

    if (!mGenIFile)
    {
        FileSize = 0;
        CurTransferSize = 0;
    }
    else
    {
        FileSize = mGenIFile->GetFileSize();
        CurTransferSize = mGenIFile->GetTransferSize();
    }

    if (0 == FileSize || CurTransferSize > FileSize)
    {
        mFileControlProgress.SetPos(0);
        CounterTxt.Format(_T("%d/%d Bytes"), 0, 0);
        mFileProgressCounter.SetWindowText(CounterTxt);
    }
    else
    {
        int Pos = (int)(100 * CurTransferSize / FileSize);
        mFileControlProgress.SetPos(Pos);
        CString CurSize, TotalSize;
        CurSize.Format(_T("%d/"), CurTransferSize);
        TotalSize.Format(_T("%d Bytes"), FileSize);
        CounterTxt = CurSize+ TotalSize;
        mFileProgressCounter.SetWindowText(CounterTxt);
    }

}

DWORD FileTransferDlg::TransferThreadHandle(LPVOID lpParam)
{
    FileTransferDlg* mThis = (FileTransferDlg*)lpParam;

    OcResult Result;

    Result = mThis->mGenIFile->OpenFile(mThis->mOpenMode);
    if (Result.IsFail())
    {
        mThis->mOperationgResult = Result;
        mThis->PostMessage(WM_USERREFRESHSTATE);
        mThis->mHandle = NULL;
        return 0;
    }

    mThis->SetTimer(0, 100, NULL);

    if (OcGenIFile::Read == mThis->mOpenMode)
        Result = mThis->mGenIFile->ReadToLocalFile(OcString(mThis->mFilePath.GetBuffer()));
    else
        Result = mThis->mGenIFile->WriteFromLocalFile(OcString(mThis->mFilePath.GetBuffer()));

    mThis->mGenIFile->CloseFile();
    mThis->KillTimer(0);
    if (Result.IsFail())
    {
        mThis->mOperationgResult = Result;
        mThis->PostMessage(WM_USERREFRESHSTATE);
        mThis->mHandle = NULL;
        return 0;
    }

    mThis->RefreshProgressState();
    
    mThis->mOperationgResult = OcResult::OK;
    mThis->PostMessage(WM_USERREFRESHSTATE);
    mThis->mHandle = NULL;
    return 0;
}


BEGIN_MESSAGE_MAP(FileTransferDlg, CDialog)
    ON_WM_CLOSE()
    ON_WM_PAINT()
    ON_CBN_SELCHANGE(IDC_COMBO_FILESEL, &FileTransferDlg::OnCbnSelchangeComboFilesel)
    ON_BN_CLICKED(IDC_BUTTON_FILEPATH, &FileTransferDlg::OnBnClickedButtonFilepath)
    ON_BN_CLICKED(IDC_BUTTON_FILEDOWNLOAD, &FileTransferDlg::OnBnClickedButtonFiledownload)
    ON_BN_CLICKED(IDC_BUTTON_FILEUPLOAD, &FileTransferDlg::OnBnClickedButtonFileupload)
    ON_WM_TIMER()
    ON_MESSAGE(WM_DEVICEDISCONNECT, &FileTransferDlg::OnDeviceDisconnect)
    ON_MESSAGE(WM_USERREFRESHSTATE, &FileTransferDlg::OnUserrefreshstate)
END_MESSAGE_MAP()


// FileTransferDlg 消息处理程序


BOOL FileTransferDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化

    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    if (mCardDlg)
    {
        mGenIFile = OcGenIFile::CreateGenIFile(mCardDlg->GetCurSelNodeMap());
    }
    else
    {
        mDeviceSelDlg = DeviceSelectDlg::CreateDeviceSelDlg(this, DeviceSelectDlg::NoStream);
        if (!mDeviceSelDlg)
        {
            PostMessage(WM_CLOSE);
            return TRUE;
        }

        SetWindowText(_T("File Control") + mDeviceSelDlg->GetTitle());
        mGenIFile = OcGenIFile::CreateGenIFile(mDeviceSelDlg->mSelectWindow.Device->GetNodeMap());
    }

    if (!mGenIFile)
    {
        CreateAttentionBox(_T("Create GenICam file control error."));
        PostMessage(WM_CLOSE);
        return TRUE;
    }

    mFileList.ResetContent();
    OcStringList FileNameList;
    mGenIFile->GetFileNameList(FileNameList);
    for (size_t i = 0; i < FileNameList.GetSize(); i++)
    {
        mFileList.InsertString((int)i, FileNameList[i].GetWchar());
    }
    mFileList.SetCurSel(0);
    CString FirstFileName;
    mFileList.GetWindowText(FirstFileName);
    mGenIFile->SetSelectedFile(OcString(FirstFileName.GetBuffer()));

    mFileControlProgress.SetRange(0, 100);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void FileTransferDlg::OnClose()
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    if (mHandle)
        return;

    CDialog::OnClose();
}


void FileTransferDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()

    bool bAvailable;
    if (!mGenIFile)
        bAvailable = false;
    else
        bAvailable = mGenIFile->IsAvailable();
    if (mHandle)
        bAvailable = false;

    if (bAvailable)
    {
        mFileList.EnableWindow(TRUE);
        
        if (mGenIFile->IsWritable())
            mFileUpLoadButton.EnableWindow(TRUE);
        else
            mFileUpLoadButton.EnableWindow(FALSE);
        
        if (mGenIFile->IsReadable())
            mFileDownLoadButton.EnableWindow(TRUE);
        else
            mFileDownLoadButton.EnableWindow(FALSE);
    }
    else
    {
        mFileList.EnableWindow(FALSE);
        mFileUpLoadButton.EnableWindow(FALSE);
        mFileDownLoadButton.EnableWindow(FALSE);
    }

    RefreshProgressState();
}


void FileTransferDlg::OnCbnSelchangeComboFilesel()
{
    // TODO: 在此添加控件通知处理程序代码
    CString FirstFileName;
    mFileList.GetWindowText(FirstFileName);
    mGenIFile->SetSelectedFile(OcString(FirstFileName.GetBuffer()));
    Invalidate();
}


void FileTransferDlg::OnBnClickedButtonFilepath()
{
    // TODO: 在此添加控件通知处理程序代码
    BOOL isOpen = TRUE;     //是否打开(否则为保存)  
    CString defaultDir = _T("");   //默认打开的文件路径  
    CString fileName = _T("");         //默认打开的文件名  
    CString filter;    //文件过虑的类型  
    filter.SetString(_T("*.*|*.*;||"));
    CFileDialog openFileDlg(isOpen, defaultDir, fileName, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, NULL);
    //openFileDlg.GetOFN().lpstrInitialDir = L"E:\\FileTest\\test.doc";  
    INT_PTR result = openFileDlg.DoModal();
    //CString filePath = defaultDir + "\\test.doc";  
    CString filePath;
    if (result == IDOK) {
        filePath = openFileDlg.GetPathName();
    }
    else
    {
        return;
    }
}


BOOL FileTransferDlg::PreTranslateMessage(MSG* pMsg)
{
    // TODO: 在此添加专用代码和/或调用基类
    
    if ((pMsg->message == WM_KEYDOWN) 
        && (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE))
        return TRUE;

    return CDialog::PreTranslateMessage(pMsg);
}


void FileTransferDlg::OnBnClickedButtonFiledownload()
{
    // TODO: 在此添加控件通知处理程序代码
    BOOL isOpen = FALSE;     //是否打开(否则为保存)  
    CString defaultDir = _T("");   //默认打开的文件路径  
    CString fileName = _T("");         //默认打开的文件名  
    CString filter;    //文件过虑的类型  
    filter.SetString(_T("*.*|*.*;||"));
    CFileDialog openFileDlg(isOpen, defaultDir, fileName, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, NULL);
    //openFileDlg.GetOFN().lpstrInitialDir = L"E:\\FileTest\\test.doc";  
    INT_PTR result = openFileDlg.DoModal();
    //CString filePath = defaultDir + "\\test.doc";  
    if (result == IDOK) {
        mFilePath = openFileDlg.GetPathName();
    }
    else
    {
        return;
    }

    mOpenMode = OcGenIFile::Read;
    mHandle = CreateThread(NULL, 0, TransferThreadHandle, this, 0, NULL);
    Invalidate();
}


void FileTransferDlg::OnBnClickedButtonFileupload()
{
    // TODO: 在此添加控件通知处理程序代码
    BOOL isOpen = TRUE;     //是否打开(否则为保存)  
    CString defaultDir = _T("");   //默认打开的文件路径  
    CString fileName = _T("");         //默认打开的文件名  
    CString filter;    //文件过虑的类型  
    filter.SetString(_T("*.*|*.*;||"));
    CFileDialog openFileDlg(isOpen, defaultDir, fileName, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, NULL);
    //openFileDlg.GetOFN().lpstrInitialDir = L"E:\\FileTest\\test.doc";  
    INT_PTR result = openFileDlg.DoModal();
    //CString filePath = defaultDir + "\\test.doc";  
    if (result == IDOK) {
        mFilePath = openFileDlg.GetPathName();
    }
    else
    {
        return;
    }


    mOpenMode = OcGenIFile::Write;
    mHandle = CreateThread(NULL, 0, TransferThreadHandle, this, 0, NULL);
    Invalidate();
}


void FileTransferDlg::OnTimer(UINT_PTR nIDEvent)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值

    if (0 == nIDEvent)
    {
        RefreshProgressState();
    }

    CDialog::OnTimer(nIDEvent);
}


afx_msg LRESULT FileTransferDlg::OnDeviceDisconnect(WPARAM wParam, LPARAM lParam)
{
    while (mHandle)
        Sleep(10);

    MSG msg;
    while (::PeekMessage(&msg, GetSafeHwnd(), WM_USERREFRESHSTATE, WM_USERREFRESHSTATE, PM_REMOVE));

    CloseAllAttentiongDlg();

    SAFE_DELETE(mGenIFile);
    PostMessage(WM_CLOSE);
    return 0;
}


afx_msg LRESULT FileTransferDlg::OnUserrefreshstate(WPARAM wParam, LPARAM lParam)
{
    if (mOperationgResult.IsFail())
        CreateAttentionBox(mOperationgResult.GetDetailDescription().GetWchar());
    else if (OcGenIFile::Read == mOpenMode)
        CreateAttentionBox(_T("Download Success!!"), _T("Success"), MB_ICONASTERISK | MB_OK);
    else
        CreateAttentionBox(_T("Upload Success!!"), _T("Success"), MB_ICONASTERISK | MB_OK);

    Invalidate();

    return 0;
}
