// DeviceConfigureIPDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceConfigureIPDlg.h"
#include "afxdialogex.h"
#include <ws2tcpip.h>
#include "OcGigeDevice.h"
#include "OCTDlg.h"
#include "OcCaptureCard.h"
#include "OcCardGigeInterface.h"

// DeviceConfigureIPDlg 对话框

IMPLEMENT_DYNAMIC(DeviceConfigureIPDlg, CDialog)

DeviceConfigureIPDlg::DeviceConfigureIPDlg(CWnd * pParent, OcDeviceInfo * Info)
    : CDialog(IDD_DIALOG_CONFIGUR_IP, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mDeviceInfo = dynamic_cast<OcGigeDeviceInfo*>(Info);
    mDeviceInfo->GetLocalNetworkConfig(mLocalConfig);
    mDeviceInfo->GetDeviceNetworkConfig(mDeviceConfig);
    mNewIP = 0;
}

DeviceConfigureIPDlg::~DeviceConfigureIPDlg()
{
}

void DeviceConfigureIPDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DeviceConfigureIPDlg, CDialog)
    ON_WM_PAINT()
    ON_BN_CLICKED(IDOK, &DeviceConfigureIPDlg::OnBnClickedOk)
END_MESSAGE_MAP()


// DeviceConfigureIPDlg 消息处理程序


void DeviceConfigureIPDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()

    SetDlgItemText(IDC_EDIT_LOCALMAC_ADDR, mLocalConfig.MAC);
    SetDlgItemText(IDC_EDIT_LOCALIP_ADDR, mLocalConfig.IP);
    SetDlgItemText(IDC_EDIT_LOCALSUBNET_MARK, mLocalConfig.SubnetMask);
    SetDlgItemText(IDC_EDIT_LOCALDEFAULT_GATEWAY, mLocalConfig.Gateway);

    SetDlgItemText(IDC_EDIT_DEVICEMAC_ADDR, mDeviceConfig.MAC);

    wchar_t IPStr[64] = { 0 };
    InetNtopW(AF_INET, &mNewIP, IPStr, 64);
    SetDlgItemText(IDC_IPADDRESS_IP, IPStr);
    SetDlgItemText(IDC_IPADDRESS_SUBNET_MARK, mLocalConfig.SubnetMask);
    SetDlgItemText(IDC_IPADDRESS_DEFAULT_GATEWAY, mLocalConfig.Gateway);
}


BOOL DeviceConfigureIPDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    DWORD LocalIP, DeviceIP;
    inet_pton(AF_INET, mLocalConfig.IP, &LocalIP);
    inet_pton(AF_INET, mDeviceConfig.IP, &DeviceIP);
    DWORD Mask;
    inet_pton(AF_INET, mLocalConfig.SubnetMask, &Mask);

    uint8_t Mac[6] = { 0 };
    ULONG AddLen = 6;
    uint32_t CheckeTime = 2;

    while (1)
    {
        mNewIP = (Mask&LocalIP) | (DeviceIP&(~Mask));
        
        if ((mNewIP&(~Mask)) != (~Mask) 
            && mNewIP != LocalIP
            && (mNewIP&(~Mask)) != 0)
        {
            break;
        }

        srand(GetTickCount());
        DeviceIP = (rand()<<16) | rand();
    }

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}




void DeviceConfigureIPDlg::OnBnClickedOk()
{
    // TODO: 在此添加控件通知处理程序代码
    //CIPAddressCtrl * pIP = (CIPAddressCtrl*)GetDlgItem(IDC_IPADDRESS_IP);
    wchar_t Addr[64] = { 0 };
    GetDlgItemText(IDC_IPADDRESS_IP, Addr, 64);
    mDeviceConfig.IP = Addr;
    GetDlgItemText(IDC_IPADDRESS_SUBNET_MARK, Addr, 64);
    mDeviceConfig.SubnetMask = Addr;
    GetDlgItemText(IDC_IPADDRESS_DEFAULT_GATEWAY, Addr, 64);
    mDeviceConfig.Gateway = Addr;

    OcResult Result;

    if (mDeviceInfo->IsCaptureCardDevice())
    {
        OcCardGigeInterface * GevInteface = dynamic_cast<OcCardGigeInterface*>(OcCaptureCard::GetInterface(mDeviceInfo));
        if (!GevInteface)
        {
            CreateAttentionBox(_T("Get capture card interface error."));
            return;
        }
        Result = GevInteface->ConfigureDeviceIP(mDeviceConfig);
    }
    else
        Result = OcGigeDevice::ConfigureDeviceIP(mDeviceConfig);

    if (Result.IsFail())
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar());
        return;
    }

    COCTDlg *mOCTDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    if (mOCTDlg)
    {
        ::PostMessage(mOCTDlg->mDeviceListDlg, WM_GIGEDEVICEFORCEIP, 0, 0);
    }

    CDialog::OnOK();
}

