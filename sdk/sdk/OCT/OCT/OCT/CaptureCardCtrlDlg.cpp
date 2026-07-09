// CaptureCardCtrlDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "CaptureCardCtrlDlg.h"
#include "afxdialogex.h"
#include "OCTDlg.h"
#include "DebugCommunicationDlg.h"
#include "FileTransferDlg.h"
#include "OcPCIeCardInfo.h"

#ifdef CAPTURECARD_ENABLE
#include "OcCaptureCard.h"
#include "OcCaptureCardDiscovery.h"
#include "OcCardGigeInterface.h"
#endif // CAPTURECARD_ENABLE



// CaptureCardCtrlDlg 对话框

IMPLEMENT_DYNAMIC(CaptureCardCtrlDlg, CDialog)

CaptureCardCtrlDlg::CaptureCardCtrlDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_CAPTURECARD_CONTROL, pParent)
    , AttentionBox(this)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
    mOCTDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    mOffsetRect = CRect(-10, -20, -10, -10);
    mCurSelectID = -1;
    mDebugDlg = NULL;

#ifdef CAPTURECARD_ENABLE

    FindCaptureCard();

#endif // CAPTURECARD_ENABLE
}

CaptureCardCtrlDlg::~CaptureCardCtrlDlg()
{
    SAFE_DELETE(mDebugDlg);

#ifdef CAPTURECARD_ENABLE

    for (size_t i = 0; i < mCardInfoList.size(); i++)
        SAFE_DELETE(mCardInfoList[i]);
    for (size_t i = 0; i < mCardList.size(); i++)
    {
        SAFE_DELETE(mCardList[i].CtrlDlg);
        OcCaptureCard::DeleteCaptureCard(mCardList[i].Card);
    }

#endif // CAPTURECARD_ENABLE

}

void CaptureCardCtrlDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LIST_PCIEMSG, mPCIeMsg);
    DDX_Control(pDX, IDC_STATIC_CARD_CTRL, mCardCtrlBox);
    DDX_Control(pDX, IDC_COMBO_CARD_SEL, mCardSelBox);
}

BEGIN_MESSAGE_MAP(CaptureCardCtrlDlg, CDialog)
#ifdef CAPTURECARD_ENABLE
    ON_CBN_SELCHANGE(IDC_COMBO_CARD_SEL, &CaptureCardCtrlDlg::OnCbnSelchangeComboCardSel)
    ON_BN_CLICKED(IDC_BUTTON_CARD_CONNECT, &CaptureCardCtrlDlg::OnBnClickedButtonCardConnect)
    ON_BN_CLICKED(IDC_BUTTON_CARD_DISCONNECT, &CaptureCardCtrlDlg::OnBnClickedButtonCardDisconnect)
    ON_WM_CLOSE()
#endif // CAPTURECARD_ENABLE
    ON_WM_INITMENU()
    ON_COMMAND(ID_CARDCONTROL_DEBUGCOMMUNICATION, &CaptureCardCtrlDlg::OnCardcontrolDebugcommunication)
    ON_COMMAND(ID_CARDCONTROL_FILETRANSFER, &CaptureCardCtrlDlg::OnCardcontrolFiletransfer)
END_MESSAGE_MAP()


// CaptureCardCtrlDlg 消息处理程序



BOOL CaptureCardCtrlDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化
    SetIcon(m_hIcon, TRUE);            // 设置大图标
    SetIcon(m_hIcon, FALSE);        // 设置小图标

    mMenu.LoadMenu(IDR_MENU_CAPTURECARD);
    SetMenu(&mMenu);


#ifdef CAPTURECARD_ENABLE

    mCardSelBox.ResetContent();
    for (size_t i = 0; i < mCardInfoList.size(); i++)
    {
        OcString Tmp;
        if (mCardInfoList[i]->GetCardType() == OcCaptureCardInfo::PCIeCard)
        {
            OcPCIeCardInfo * PCIeCardInfo = dynamic_cast<OcPCIeCardInfo*>(mCardInfoList[i]);
            Tmp.Format(" [PCIe %d-%d-%d]"
                , PCIeCardInfo->GetPCIeBusNumber()
                , PCIeCardInfo->GetPCIeDeviceNumber()
                , PCIeCardInfo->GetPCIeFunctionNumber()
            );
        }
        else
            Tmp = L"Unknow Card";
        mCardSelBox.InsertString((int)i, (mCardInfoList[i]->GetCardName() + Tmp).GetWchar());
    }

    if (mCurSelectID < 0)
        mCurSelectID = 0;

    mCardSelBox.SetCurSel(mCurSelectID);

    DWORD dwStyle = mPCIeMsg.GetExtendedStyle();
    dwStyle |= LVS_EX_FULLROWSELECT; //整行选中，当鼠标点击某个单元式那一整行都选中。
    dwStyle |= LVS_EX_GRIDLINES; //添加网格线。
    mPCIeMsg.SetExtendedStyle(dwStyle);

    CRect ret;
    mPCIeMsg.GetClientRect(ret);
    int Width = ret.Width() - 26;
    mPCIeMsg.InsertColumn(0, L"Type", LVCFMT_LEFT, Width / 2);
    mPCIeMsg.InsertColumn(1, L"Value", LVCFMT_LEFT, Width / 2);

    mPCIeMsg.InsertItem(0, L"Device ID");
    mPCIeMsg.InsertItem(1, L"Vendor ID");
    mPCIeMsg.InsertItem(2, L"Max Payload Size Supported");
    mPCIeMsg.InsertItem(3, L"Max Payload Size");
    mPCIeMsg.InsertItem(4, L"Current Link Speed");
    mPCIeMsg.InsertItem(5, L"Negotiated Link Width");

    RefreshDlg();

#endif // CAPTURECARD_ENABLE

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}

OcResult CaptureCardCtrlDlg::SetCrossNetworkIPList(std::vector<OcString>& IPList)
{
#ifdef CAPTURECARD_ENABLE

    for (size_t i = 0; i < mCardList.size(); i++)
    {
        if (!mCardList[i].Card)
            continue;

        std::vector<OcCardInterface*>Interface;
        OcResult Result = mCardList[i].Card->GetInterfaceList(Interface);
        if (Result.IsFail())
        {
            CreateAttentionBox(Result.GetDetailDescription().GetWchar());
            continue;
        }

        for (size_t j = 0; j < Interface.size(); j++)
        {
            OcCardGigeInterface * GevInterface = dynamic_cast<OcCardGigeInterface*>(Interface[j]);
            if (GevInterface)
            {
                OcResult Result = GevInterface->SetCrossNetworkIPList(IPList);
                if (Result.IsFail())
                    return Result;
            }
        }
    }


#endif // CAPTURECARD_ENABLE
    return OcResult::OK;
}

OcResult CaptureCardCtrlDlg::GetDeviceInfoList(std::vector<OcDeviceInfo*>& DeviceList)
{
#ifdef CAPTURECARD_ENABLE

    for (size_t i = 0; i < mCardList.size(); i++)
    {
        if (!mCardList[i].Card)
            continue;
        
        std::vector<OcCardInterface*>Interface;
        OcResult Result = mCardList[i].Card->GetInterfaceList(Interface);
        if (Result.IsFail())
        {
            CreateAttentionBox(Result.GetDetailDescription().GetWchar());
            continue;
        }

        for (size_t j = 0; j < Interface.size(); j++)
        {
            std::vector<OcDeviceInfo*>List;
            Interface[j]->GetDeviceInfoList(List);
            DeviceList.insert(DeviceList.end(), List.begin(), List.end());
        }
    }


#endif // CAPTURECARD_ENABLE
    return OcResult::OK;
}

OcResult CaptureCardCtrlDlg::CreateDevice(OcDeviceInfo * Info, OcDevice *& Device)
{
#ifdef CAPTURECARD_ENABLE

    OcResult Result(OcResult::FAIL, "Invalid device.");
    for (size_t i = 0; i < mCardList.size(); i++)
    {
        if (!mCardList[i].Card)
            continue;

        Device = mCardList[i].Card->CreateDevice(Info, &Result);
        if (Result.IsOK())
            break;
    }

    return Result;
#else
    return OcResult(OcResult::FAIL, "Capture card disable.");;
#endif // CAPTURECARD_ENABLE
}

OcGenINodeMap * CaptureCardCtrlDlg::GetCurSelNodeMap() const
{
#ifdef CAPTURECARD_ENABLE

    if (!mCardList.size())
        return NULL;

    if (mCardList[mCurSelectID].Card)
        return mCardList[mCurSelectID].Card->GetNodeMap();
    else
        return NULL;

#else
    return NULL;
#endif // CAPTURECARD_ENABLE

}



#ifdef CAPTURECARD_ENABLE

void CaptureCardCtrlDlg::FindCaptureCard()
{
    if (mCardInfoList.size())
        return;

    OcCaptureCardDiscovery CardFind;
    CardFind.FindCaptureCard();

    for (size_t i = 0; i < CardFind.GetCaptureCardCount(); i++)
    {
        mCardInfoList.push_back(CardFind.GetCaptureCardInfo(i)->CloneCardDeviceInfo());
        CardParam NewCard = { 0 };
        mCardList.push_back(NewCard);
    }
}

void CaptureCardCtrlDlg::CreateControlMenuMap(int ID, OcCaptureCard * Card)
{
    CardParam * Param = &mCardList[ID];

    Param->CtrlDlg = new GenICamDlg(this);
    Param->CtrlDlg->Create(IDD_DIALOG_GENICAM_MENU, this);
    Param->CtrlDlg->ShowWindow(SW_HIDE);

    Param->Card = Card;
    Param->CtrlDlg->CreateMenuMap(Card->GetNodeMap()->GetRootNode());
    Param->CtrlDlg->SetGenICamPollingEnable(true);

    CRect Rect;
    mCardCtrlBox.GetWindowRect(Rect);
    ScreenToClient(Rect);
    Rect.InflateRect(mOffsetRect);
    Param->CtrlDlg->MoveWindow(Rect);
}

void CaptureCardCtrlDlg::RefreshDlg()
{
    if (!mCardInfoList.size())
    {
        GetDlgItem(IDC_BUTTON_CARD_CONNECT)->EnableWindow(0);
        GetDlgItem(IDC_BUTTON_CARD_DISCONNECT)->EnableWindow(0);
        return;
    }

    OcCaptureCard * Card = mCardList[mCurSelectID].Card;
    
    GetDlgItem(IDC_BUTTON_CARD_CONNECT)->EnableWindow(Card == NULL);
    GetDlgItem(IDC_BUTTON_CARD_DISCONNECT)->EnableWindow(Card != NULL);

    OcPCIeCardInfo* PCIeCardInfo = dynamic_cast<OcPCIeCardInfo*>(mCardInfoList[mCurSelectID]);

    if (PCIeCardInfo)
    {
        OcPCIeCardInfo::PCIeCapabilityMsg Msg;
        OcResult Result = PCIeCardInfo->GetPCIeCapabilityMessage(Msg);
        if (Result.IsFail())
        {
            CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Capture card control error"));
            return;
        }

        CString tmp;
        tmp.Format(L"%04X", PCIeCardInfo->GetPCIeDeviceID());
        mPCIeMsg.SetItemText(0, 1, tmp);
        tmp.Format(L"%04X", PCIeCardInfo->GetPCIeVendorID());
        mPCIeMsg.SetItemText(1, 1, tmp);
        tmp.Format(L"%d Bytes", Msg.MaxPayloadSizeSupported);
        mPCIeMsg.SetItemText(2, 1, tmp);
        tmp.Format(L"%d Bytes", Msg.MaxPayloadSize);
        mPCIeMsg.SetItemText(3, 1, tmp);
        tmp.Format(L"%.01f GT/s", Msg.CurrentLinkSpeeds);
        mPCIeMsg.SetItemText(4, 1, tmp);
        tmp.Format(L"x%d", Msg.NegotiatedLinkWidth);
        mPCIeMsg.SetItemText(5, 1, tmp);
    }
    else
    {
        for (int i = 0; i < 6; i++)
        {
            mPCIeMsg.SetItemText(i, 1, L"");
        }
    }

    for (size_t i = 0; i < mCardList.size(); i++)
    {
        if (!mCardList[i].CtrlDlg)
            continue;

        if (i == (size_t)mCurSelectID)
            mCardList[i].CtrlDlg->ShowWindow(SW_SHOWNORMAL);
        else
            mCardList[i].CtrlDlg->ShowWindow(SW_HIDE);
    }
}

void CaptureCardCtrlDlg::OnCbnSelchangeComboCardSel()
{
    // TODO: 在此添加控件通知处理程序代码
    if (mCurSelectID == mCardSelBox.GetCurSel())
        return;

    mCurSelectID = mCardSelBox.GetCurSel();
    RefreshDlg();
}

void CaptureCardCtrlDlg::OnBnClickedButtonCardConnect()
{
    // TODO: 在此添加控件通知处理程序代码
    OcResult Result;
    OcCaptureCard * Card = OcCaptureCard::CreateCaptureCardControl(mCardInfoList[mCurSelectID], &Result);
    if (!Card)
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("Capture card control error"));
        return;
    }

    std::vector<OcCardInterface*>Interface;
    Result = Card->GetInterfaceList(Interface);
    if (Result.IsFail())
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar());
        OcCaptureCard::DeleteCaptureCard(Card);
        return;
    }

    for (size_t i = 0; i < Interface.size(); i++)
        Interface[i]->FindDeviceEnable();

    CreateControlMenuMap(mCurSelectID, Card);

    RefreshDlg();
}


void CaptureCardCtrlDlg::OnBnClickedButtonCardDisconnect()
{
    // TODO: 在此添加控件通知处理程序代码
    OcResult Result;
    if (!mCardList[mCurSelectID].Card->IsCanbeDeleted(&Result))
    {
        CreateAttentionBox(Result.GetDetailDescription().GetWchar());
        return;
    }

    if (mDebugDlg)
    {
        if (IsWindow(mDebugDlg->m_hWnd))
            mDebugDlg->OnCancel();
    }

    SAFE_DELETE(mCardList[mCurSelectID].CtrlDlg);
    OcCaptureCard::DeleteCaptureCard(mCardList[mCurSelectID].Card);
    RefreshDlg();
}

void CaptureCardCtrlDlg::OnClose()
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值

    GetParent()->EnableWindow();
    GetParent()->SetFocus();
    ShowWindow(SW_HIDE);

    //__super::OnClose();
}

#endif // CAPTURECARD_ENABLE


#define MENUFLAG_CONNECT \
(Connected? MF_BYCOMMAND : (MF_DISABLED | MF_GRAYED))

void CaptureCardCtrlDlg::OnInitMenu(CMenu* pMenu)
{
    __super::OnInitMenu(pMenu);

    // TODO: 在此处添加消息处理程序代码

    bool Connected = false;

#ifdef CAPTURECARD_ENABLE

    if (mCardList.size() == 0)
        Connected = false;
    else
        Connected = (NULL != mCardList[mCurSelectID].Card);
#endif // CAPTURECARD_ENABLE
    
    mMenu.EnableMenuItem(ID_CARDCONTROL_FILETRANSFER, MENUFLAG_CONNECT);
    mMenu.EnableMenuItem(ID_CARDCONTROL_DEBUGCOMMUNICATION, MENUFLAG_CONNECT);
}


void CaptureCardCtrlDlg::OnCardcontrolDebugcommunication()
{
    // TODO: 在此添加命令处理程序代码
    if (!mDebugDlg)
    {
        mDebugDlg = new DebugCommunicationDlg(this);
        mDebugDlg->mCardDlg = this;
    }

    mDebugDlg->Create(IDD_DIALOG_DEBUG_COMMUNICATION);//, GetDesktopWindow());
    mDebugDlg->ShowWindow(SW_SHOWNORMAL);
    mDebugDlg->SetFocus();
}


void CaptureCardCtrlDlg::OnCardcontrolFiletransfer()
{
    // TODO: 在此添加命令处理程序代码
    FileTransferDlg Dlg(this);
    EnableWindow(FALSE);
    Dlg.DoModal();
    EnableWindow(TRUE);
}
