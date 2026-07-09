#pragma once

#include "OcDevice.h"
#include "OcGenIFile.h"
#include "DeviceSelectDlg.h"

// FileTransferDlg 对话框

class CaptureCardCtrlDlg;

class FileTransferDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(FileTransferDlg)

public:
    FileTransferDlg(CWnd* pParent = NULL);   // 标准构造函数
    FileTransferDlg(CaptureCardCtrlDlg * CardDlg);
    virtual ~FileTransferDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_FILE_TRANSFER };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

private:
    void RefreshProgressState(void);
    static DWORD WINAPI TransferThreadHandle(LPVOID lpParam);

private:
    HICON m_hIcon;
    CComboBox mFileList;
    CButton mFileUpLoadButton;
    CButton mFileDownLoadButton;
    CProgressCtrl mFileControlProgress;
    CStatic mFileProgressCounter;
    CString mFilePath;
    DeviceSelectDlg* mDeviceSelDlg;
    CaptureCardCtrlDlg * mCardDlg;

private:
    OcGenIFile* mGenIFile;
    HANDLE mHandle;
    OcGenIFile::OpenMode mOpenMode;
    OcResult mOperationgResult;

public:
    virtual BOOL OnInitDialog();
    afx_msg void OnClose();
    afx_msg void OnPaint();
    afx_msg void OnCbnSelchangeComboFilesel();
    afx_msg void OnBnClickedButtonFilepath();
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnBnClickedButtonFiledownload();
    afx_msg void OnBnClickedButtonFileupload();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
protected:
    afx_msg LRESULT OnDeviceDisconnect(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnUserrefreshstate(WPARAM wParam, LPARAM lParam);
};
