
// MFCDriverInstallDlg.cpp : implementation file
//

#include "stdafx.h"
#include "MFCDriverInstall.h"
#include "MFCDriverInstallDlg.h"
#include "afxdialogex.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BOOL IsWow64();

// CAboutDlg dialog used for App About

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ABOUTBOX };
#endif

    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CMFCDriverInstallDlg dialog



CMFCDriverInstallDlg::CMFCDriverInstallDlg(CWnd* pParent /*=NULL*/)
    : CDialogEx(IDD_MFCDRIVERINSTALL_DIALOG, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMFCDriverInstallDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDOK2, GigeInstallButton);
    DDX_Control(pDX, IDOK3, GigeUninstallButton);
    DDX_Control(pDX, IDC_STATIC_OCAM, GigeDriverInstallState);
    DDX_Control(pDX, IDC_STATIC_OCAM2, U3VInstallState);
    DDX_Control(pDX, IDOK4, U3VInstallCButton);
    DDX_Control(pDX, IDOK5, U3VUninstallCButton);
    DDX_Control(pDX, IDC_STATIC_OCAM3, GigeVersion);
    DDX_Control(pDX, IDC_STATIC_OCAM4, U3VVersion);
}

BEGIN_MESSAGE_MAP(CMFCDriverInstallDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_BN_CLICKED(IDOK2, &CMFCDriverInstallDlg::OnBnClickedOk2)
    ON_BN_CLICKED(IDOK3, &CMFCDriverInstallDlg::OnBnClickedOk3)
    ON_BN_CLICKED(IDOK5, &CMFCDriverInstallDlg::OnBnClickedOkU3vUninstall)
    ON_BN_CLICKED(IDOK4, &CMFCDriverInstallDlg::OnBnClickedOkU3vInstall)
END_MESSAGE_MAP()

void MsgWindowsShow(int bOK, CHAR * String)
{
    if (bOK)
    {
        MessageBoxA(NULL,
            String,
            "OK",
            MB_ICONINFORMATION | MB_OK);
    }
    else
    {
        MessageBoxA(NULL,
            String,
            "Error",
            MB_ICONERROR | MB_OK);
    }

    return;
}

// CMFCDriverInstallDlg message handlers

BOOL CMFCDriverInstallDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // Add "About..." menu item to system menu.

    // IDM_ABOUTBOX must be in the system command range.
    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != NULL)
    {
        BOOL bNameValid;
        CString strAboutMenu = L"About";
        bNameValid = TRUE;// strAboutMenu.LoadString(IDS_ABOUTBOX);
        ASSERT(bNameValid);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    // Set the icon for this dialog.  The framework does this automatically
    //  when the application's main window is not a dialog
    SetIcon(m_hIcon, TRUE);            // Set big icon
    SetIcon(m_hIcon, FALSE);        // Set small icon

    RenewU3vInstallState();
    RenewGigeInstallState();

    //x86 version running in x64 os 
    if (IsWow64())
    {
        MsgWindowsShow(FALSE, "[caution]x86 version .exe running in x64 system");
    }

    return TRUE;  // return TRUE  unless you set the focus to a control
}

void CMFCDriverInstallDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialogEx::OnSysCommand(nID, lParam);
    }
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CMFCDriverInstallDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this); // device context for painting

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        // Center icon in client rectangle
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // Draw the icon
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CMFCDriverInstallDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CMFCDriverInstallDlg::OnBnClickedOk2()
{
    GigeInstallButton.EnableWindow(FALSE);
    GigeUninstallButton.EnableWindow(FALSE);

    GigeDriverInstallState.SetWindowTextW(L"Installing...");
    //GigeDriverDescriptionText.SetWindowTextW(L" ");

    int hr = DrvInstall.GIGE_InstallDriver(OCAM_GIGE_DRV_INF);

    if (S_OK == hr)
    {
        MsgWindowsShow(TRUE, "Install Gige Driver Success!");
    }
    else
    {
        MsgWindowsShow(FALSE, "Install Gige Driver Fail!");
    }

    RenewGigeInstallState();
    return;
}


void CMFCDriverInstallDlg::OnBnClickedOk3()
{

    GigeInstallButton.EnableWindow(FALSE);
    GigeUninstallButton.EnableWindow(FALSE);
    GigeDriverInstallState.SetWindowTextW(L"Uninstalling...");
    //GigeDriverDescriptionText.SetWindowTextW(L" ");

    int hr = DrvInstall.GIGE_UnInstallDriver();

    if (S_OK == hr)
    {
        MsgWindowsShow(TRUE, "Uninstall Gige Driver Success!");
    }
    else
    {
        MsgWindowsShow(FALSE, "Uninstall Gige Driver Fail!");
    }

    RenewGigeInstallState();

    return;
}

void CMFCDriverInstallDlg::OnBnClickedOkU3vUninstall()
{
    int errCode;
    CHAR Buffer[128] = {0,};
    
    U3VUninstallCButton.EnableWindow(FALSE);
    U3VInstallCButton.EnableWindow(FALSE);
   
    U3VInstallState.SetWindowTextW(L"Uninstalling....");
 
    errCode = DrvInstall.U3V_UnInstallDriver(OCAM_U3V_DRV_INF);
    if (0 == errCode)
    {
        MsgWindowsShow(TRUE, "Uninstall U3V Driver Success!");
    }
    else
    {
        sprintf_s(Buffer, sizeof(Buffer), "Uninstall U3V Driver Fail!ErrorCode %d.", errCode);
        MsgWindowsShow(FALSE, Buffer);
    }

    RenewU3vInstallState();
    
    return;
}


void CMFCDriverInstallDlg::OnBnClickedOkU3vInstall()
{
    int errCode;
    CHAR Buffer[128] = {0,};

    U3VUninstallCButton.EnableWindow(FALSE);
    U3VInstallCButton.EnableWindow(FALSE);

    U3VInstallState.SetWindowTextW(L"Installing....");

    errCode = DrvInstall.U3V_InstallDriver(OCAM_U3V_DRV_INF);//u3v_install_driver();
    if (0 == errCode)
    {
        MsgWindowsShow(TRUE, "Install U3V Driver Success!");
    }
    else
    {
        sprintf_s(Buffer, sizeof(Buffer),"Install U3V Driver Fail!ErrorCode %d.", errCode);    
        MsgWindowsShow(FALSE, Buffer);
    }

    RenewU3vInstallState();

    return;
}

void CMFCDriverInstallDlg::RenewU3vInstallState()
{
    int rst = 0;
    char DriverVer[128] = {0,};
    wchar_t VerW[128] = {0,};
    
    rst = DrvInstall.U3V_GetInstallState();
    DrvInstall.U3V_GetDriverVersion(DriverVer);

    MultiByteToWideChar(CP_ACP, 0, DriverVer , -1, VerW , 128);
    
    if (rst == 0)
    {
        U3VInstallCButton.EnableWindow(FALSE);
        U3VUninstallCButton.EnableWindow(TRUE);
        U3VInstallState.SetWindowTextW(L"Installed");

        U3VVersion.SetWindowTextW(VerW);
    }
    else
    {
        U3VInstallCButton.EnableWindow(TRUE);
        U3VUninstallCButton.EnableWindow(FALSE);
        U3VInstallState.SetWindowTextW(L"Not Installed");

        U3VVersion.SetWindowTextW(VerW);
    }

    return;
}

void CMFCDriverInstallDlg::RenewGigeInstallState()
{
    int rst = 0;
    char DriverVer[128] = {0,};
    wchar_t VerW[128] = {0,};
    
    rst = DrvInstall.GIGE_GetInstallState();
    DrvInstall.GIGE_GetDriverVersion(DriverVer);

    MultiByteToWideChar(CP_ACP, 0, DriverVer , -1, VerW , 128);

    if (S_OK == rst)
    {
        GigeInstallButton.EnableWindow(FALSE);
        GigeUninstallButton.EnableWindow(TRUE);
        GigeDriverInstallState.SetWindowTextW(L"Installed");

        GigeVersion.SetWindowTextW(VerW);
    }
    else
    {
        GigeInstallButton.EnableWindow(TRUE);
        GigeUninstallButton.EnableWindow(FALSE);
        GigeDriverInstallState.SetWindowTextW(L"Not Installed");
        GigeVersion.SetWindowTextW(VerW);
    }

    return;
}

