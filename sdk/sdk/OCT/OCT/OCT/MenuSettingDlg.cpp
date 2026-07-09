// MenuSettingDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "MenuSettingDlg.h"
#include "afxdialogex.h"


// MenuSettingDlg 对话框

IMPLEMENT_DYNAMIC(MenuSettingDlg, CDialog)

MenuSettingDlg::MenuSettingDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_MENU_SETTING, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

MenuSettingDlg::~MenuSettingDlg()
{
}

void MenuSettingDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_TAB_MENUSETTING, mTabMenu);
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(MenuSettingDlg, CDialog)
    ON_WM_PAINT()
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_MENUSETTING, &MenuSettingDlg::OnTcnSelchangeTabMenusetting)
    ON_BN_CLICKED(IDC_BUTTON_SETTING_OK, &MenuSettingDlg::OnBnClickedButtonSettingOk)
END_MESSAGE_MAP()


// MenuSettingDlg 消息处理程序


BOOL MenuSettingDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    mCommunication.Create(IDD_DIALOG_SETTING_COMM, this);
    mCommunication.ShowWindow(SW_HIDE);
    mGigeStream.Create(IDD_DIALOG_SETTING_GIGESTREAM, this);
    mGigeStream.ShowWindow(SW_HIDE);
    mU3vStream.Create(IDD_DIALOG_SETTING_U3VSTREAM, this);
    mU3vStream.ShowWindow(SW_HIDE);

    mTabMenu.InsertItem(0, _T("Communication Control"));
    mTabMenu.InsertItem(1, _T("GEV Stream Control"));
    mTabMenu.InsertItem(2, _T("U3V Stream Control"));
    mTabMenu.SetCurSel(0);

    CRect TabRect;
    mTabMenu.GetWindowRect(TabRect);
    ScreenToClient(TabRect);

    TabRect.InflateRect(0, -23, 0, 0);
    mCommunication.MoveWindow(TabRect);
    mGigeStream.MoveWindow(TabRect);
    mU3vStream.MoveWindow(TabRect);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void MenuSettingDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()

    OnTcnSelchangeTabMenusetting(NULL, NULL);
}


void MenuSettingDlg::OnTcnSelchangeTabMenusetting(NMHDR *pNMHDR, LRESULT *pResult)
{
    // TODO: 在此添加控件通知处理程序代码
    if (pResult)
        *pResult = 0;

    int CurSel = mTabMenu.GetCurSel();
    if (0 == CurSel)
    {
        mCommunication.ShowWindow(SW_SHOW);
        mGigeStream.ShowWindow(SW_HIDE);
        mU3vStream.ShowWindow(SW_HIDE);
    }
    else if (1 == CurSel)
    {
        mCommunication.ShowWindow(SW_HIDE);
        mGigeStream.ShowWindow(SW_SHOW);
        mU3vStream.ShowWindow(SW_HIDE);
    }
    else if (2 == CurSel)
    {
        mCommunication.ShowWindow(SW_HIDE);
        mGigeStream.ShowWindow(SW_HIDE);
        mU3vStream.ShowWindow(SW_SHOW);
    }

    SetFocus();
}


void MenuSettingDlg::OnBnClickedButtonSettingOk()
{
    // TODO: 在此添加控件通知处理程序代码

    mCommunication.Set();
    mGigeStream.Set();
    mU3vStream.Set();

    CreateAttentionBox(_T("The parameters will take effect after reconnection."), _T("Attention"), MB_ICONINFORMATION | MB_OK);

    CDialog::OnOK();
}
