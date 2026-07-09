// DeviceListDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "DeviceListDlg.h"
#include "afxdialogex.h"
#include "OCTDlg.h"
#include "OcGigeDeviceInfo.h"

// DeviceListDlg 对话框

IMPLEMENT_DYNAMIC(DeviceListDlg, CDialog)

DeviceListDlg::DeviceListDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_DEVICELIST, pParent)
{
    OnInitFinish = false;
    mHandle = NULL;
    std::vector<OcString*>().swap(mDevicePath);
    mRBMenuCtrl = NULL;
    std::vector<DeviceStatus>().swap(mDeviceList);
    mDeviceDiscovery = new OcDeviceDiscovery();
}

DeviceListDlg::~DeviceListDlg()
{
    mStartThread = false;
    while (mHandle)
    {
        Sleep(100);
    }

    for (size_t i = 0; i < mDevicePath.size(); i++)
    {
        delete mDevicePath[i];
    }
    std::vector<OcString*>().swap(mDevicePath);

    SAFE_DELETE(mRBMenuCtrl);

    for (size_t i = 0; i < mDeviceList.size(); i++)
    {
        SAFE_DELETE(mDeviceList[i].Info);
    }
    std::vector<DeviceStatus>().swap(mDeviceList);

    SAFE_DELETE(mDeviceDiscovery);
}

void DeviceListDlg::DoDataExchange(CDataExchange* pDX)
{
    DDX_Control(pDX, IDC_TREE_DEVICELIST, mDeviceTree);
    CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(DeviceListDlg, CDialog)
    ON_WM_SIZE()
    ON_NOTIFY(NM_RCLICK, IDC_TREE_DEVICELIST, &DeviceListDlg::OnNMRClickTreeDevicelist)
    ON_MESSAGE(WM_USERREFRESHSTATE, &DeviceListDlg::OnUserRefreshState)
    ON_WM_ERASEBKGND()
    ON_COMMAND_RANGE(ID_RBMENU_USERITEM, ID_RBMENU_USERITEM + MAX_RBMENU_ITEMCNT, OnRBMenuDone)
    ON_NOTIFY(NM_CLICK, IDC_TREE_DEVICELIST, &DeviceListDlg::OnNMClickTreeDevicelist)
    ON_WM_PAINT()
    ON_MESSAGE(WM_GIGEDEVICEFORCEIP, &DeviceListDlg::OnGigedeviceforceip)
    ON_MESSAGE(WM_DEVICELISTREFRESH, &DeviceListDlg::OnDevicelistrefresh)
    ON_NOTIFY(NM_DBLCLK, IDC_TREE_DEVICELIST, &DeviceListDlg::OnNMDblclkTreeDevicelist)
END_MESSAGE_MAP()


// DeviceListDlg 消息处理程序


BOOL DeviceListDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    // TODO:  在此添加额外的初始化

    mOctDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());
    mDeviceDisDlg = &mOctDlg->mDeviceDisDlg;

    ModifyStyle(0, WS_CLIPCHILDREN);

    mRBMenuCtrl = new RightButtonMenuCtrl(this, RightButtonMenuCtrl::DeviceListMenu);

    mRoot = mDeviceTree.InsertItem(_T("Device"), 0, 0);
    mGige = mDeviceTree.InsertItem(_T("Gige"), 1, 1, mRoot, TVI_LAST);
    mU3V = mDeviceTree.InsertItem(_T("U3V"), 1, 1, mRoot, TVI_LAST);
    ExpandAllTree(mDeviceTree.GetRootItem());

    OnInitFinish = true;
    mStartThread = true;
    mHandle = CreateThread(NULL, 0, RefreshThreadHandle, this, 0, NULL);

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}

void DeviceListDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialog::OnSize(nType, cx, cy);

    // TODO: 在此处添加消息处理程序代码
    if (nType == SIZE_RESTORED || nType == SIZE_MAXIMIZED)//窗体大小发生变动。处理函数resize
    {
        if (!OnInitFinish)
            return;

        CRect DlgRect;
        GetClientRect(DlgRect);
        mDeviceTree.MoveWindow(DlgRect);
        //UpdateWindow();
        Invalidate();
    }
}

void DeviceListDlg::OnNMClickTreeDevicelist(NMHDR *pNMHDR, LRESULT *pResult)
{
    // TODO: 在此添加控件通知处理程序代码
    *pResult = 0;

    CPoint pt;
    GetCursorPos(&pt);
    mDeviceTree.ScreenToClient(&pt);
    UINT uFlags = 0;
    HTREEITEM hItem = mDeviceTree.HitTest(pt, &uFlags);
    mDeviceTree.SelectItem(hItem);
    if (mRoot == hItem || mGige == hItem || mU3V == hItem)
        return;

    if ((hItem != NULL) && (TVHT_ONITEM & uFlags))     //如果点击的位置是在节点位置上面
    {
        mDeviceListDlgMutex.lock();
        size_t ID = mDeviceTree.GetItemData(hItem);
        if (ID < mDeviceList.size())
            mDeviceDisDlg->SetSelWindow(mDeviceList[ID].Info);
        mDeviceListDlgMutex.unlock();
    }
}

void DeviceListDlg::OnNMRClickTreeDevicelist(NMHDR *pNMHDR, LRESULT *pResult)
{
    // TODO: 在此添加控件通知处理程序代码
    *pResult = 0;

    CPoint pt;
    GetCursorPos(&pt);
    mDeviceTree.ScreenToClient(&pt);
    UINT uFlags = 0;
    HTREEITEM hItem = mDeviceTree.HitTest(pt, &uFlags);
    mDeviceTree.SelectItem(hItem);
    if (mRoot == hItem || mGige == hItem || mU3V == hItem)
        return;

    if ((hItem != NULL) && (TVHT_ONITEM & uFlags))     //如果点击的位置是在节点位置上面
    {
        mDeviceTree.ClientToScreen(&pt);
        mDeviceListDlgMutex.lock();
        size_t ID = mDeviceTree.GetItemData(hItem);
        if (ID < mDeviceList.size())
        {
            mDeviceDisDlg->SetSelWindow(mDeviceList[ID].Info);
            mDeviceListDlgMutex.unlock();
            mRBMenuCtrl->CreateMenu(pt, ID);
        }
        else
        {
            mDeviceListDlgMutex.unlock();
        }
    }

}

void DeviceListDlg::OnNMDblclkTreeDevicelist(NMHDR *pNMHDR, LRESULT *pResult)
{
    // TODO: 在此添加控件通知处理程序代码
    *pResult = 0;

    CPoint pt;
    GetCursorPos(&pt);
    mDeviceTree.ScreenToClient(&pt);
    UINT uFlags = 0;
    HTREEITEM hItem = mDeviceTree.HitTest(pt, &uFlags);
    mDeviceTree.SelectItem(hItem);
    if (mRoot == hItem || mGige == hItem || mU3V == hItem)
        return;

    if ((hItem != NULL) && (TVHT_ONITEM & uFlags))     //如果点击的位置是在节点位置上面
    {
        size_t WindowID;
        OcDeviceInfo* DevInfo = NULL;
        CString DevName;

        mDeviceListDlgMutex.lock();
        size_t ID = mDeviceTree.GetItemData(hItem);
        if (ID < mDeviceList.size())
        {
            mDeviceDisDlg->SetSelWindow(mDeviceList[ID].Info);
            if (mDeviceList[ID].Info->IsCanConnect())
            {
                for (WindowID = 0; WindowID < mDeviceDisDlg->GetWindowCount(); WindowID++)
                {
                    if (mDeviceDisDlg->IsFree(WindowID))
                    {
                        DevInfo = mDeviceList[ID].Info->CloneDeviceInfo();
                        DevName = mDeviceList[ID].ItemName;
                        break;
                    }
                }
            }
        }
        mDeviceListDlgMutex.unlock();

        if (DevInfo)
        {
            mDeviceDisDlg->CreateAndConnectDevice(WindowID, DevInfo, DevName);
            SAFE_DELETE(DevInfo);
        }
    }

}

afx_msg LRESULT DeviceListDlg::OnUserRefreshState(WPARAM wParam, LPARAM lParam)
{
    RefreshDeviceList();
    return 0;
}

BOOL DeviceListDlg::OnEraseBkgnd(CDC* pDC)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    return TRUE;
    //return CDialog::OnEraseBkgnd(pDC);
}

void DeviceListDlg::OnRBMenuDone(UINT uID)
{
    // TODO: 在此添加命令处理程序代码
    mRBMenuCtrl->OnCommand(uID);
}

void DeviceListDlg::ExpandAllTree(HTREEITEM hTreeItem)
{
    if (!mDeviceTree.ItemHasChildren(hTreeItem))//如果树控件根节点没有子节点则返回
        return;

    HTREEITEM hNextItem = mDeviceTree.GetChildItem(hTreeItem);//若树控件的根节点有子节点则获取根节点的子节点
    while (hNextItem != NULL)//若有
    {
        ExpandAllTree(hNextItem);//递归，展开子节点下的所有子节点
        hNextItem = mDeviceTree.GetNextItem(hNextItem, TVGN_NEXT);//获取根节点的下一个子节点
    }
    mDeviceTree.Expand(hTreeItem, TVE_EXPAND);//展开节点
}

void DeviceListDlg::DeleteAllTree(HTREEITEM hTreeItem)
{
    if (!hTreeItem)
        return;

    if (mDeviceTree.ItemHasChildren(hTreeItem))
    {
        HTREEITEM hChildItem = mDeviceTree.GetChildItem(hTreeItem);
        DeleteAllTree(hChildItem);
    }

    HTREEITEM hNextItem = mDeviceTree.GetNextItem(hTreeItem, TVGN_NEXT);
    mDeviceTree.DeleteItem(hTreeItem);
    DeleteAllTree(hNextItem);
}

DWORD DeviceListDlg::RefreshThreadHandle(LPVOID lpParam)
{
    DeviceListDlg* mThis = (DeviceListDlg*)lpParam;
    size_t TimeCnt = 0;
    std::vector<OcString>CrossNetworkIPList;

    std::vector<OcString>().swap(CrossNetworkIPList);

    while (mThis->mStartThread)
    {
        if (0 == TimeCnt % 10)
        {
            if (mThis->mDeviceListDlgMutex.try_lock())
            {
                TimeCnt = 0;
                mThis->mDeviceCrossNetworkSetting.GetCrossNetworkIPList(CrossNetworkIPList);
                mThis->mDeviceDiscovery->SetCrossNetworkIPList(CrossNetworkIPList);
                mThis->mDeviceDiscovery->Find();
                mThis->mDeviceListDlgMutex.unlock();
                ::PostMessage(mThis->GetSafeHwnd(), WM_USERREFRESHSTATE, 0, 0);
            }
        }
        Sleep(100);
        TimeCnt++;
    }

    std::vector<OcString>().swap(CrossNetworkIPList);

    mThis->mHandle = NULL;
    return 0;
}

void DeviceListDlg::RefreshDeviceList()
{
    if (!mDeviceListDlgMutex.try_lock())
        return;

    HTREEITEM GigeChildItem = mDeviceTree.GetChildItem(mGige);
    HTREEITEM U3VChildItem = mDeviceTree.GetChildItem(mU3V);

    for (size_t i = 0; i < mDeviceList.size(); i++)
    {
        SAFE_DELETE(mDeviceList[i].Info);
    }
    std::vector<DeviceStatus>().swap(mDeviceList);

    for (size_t i = 0; i < mDeviceDiscovery->GetDeviceCount(); i++)
    {
        mDeviceList.push_back(GetStatus(mDeviceDiscovery->GetDeviceInfo(i)->CloneDeviceInfo()));
    }

    CaptureCardCtrlDlg * CardCtrl = mOctDlg->mCardDlg;
    
    std::vector<OcString>CrossNetworkIPList;
    mDeviceCrossNetworkSetting.GetCrossNetworkIPList(CrossNetworkIPList);
    CardCtrl->SetCrossNetworkIPList(CrossNetworkIPList);
    
    std::vector<OcDeviceInfo*>InfoList;
    CardCtrl->GetDeviceInfoList(InfoList);
    
    for (size_t i = 0; i < InfoList.size(); i++)
    {
        mDeviceList.push_back(GetStatus(InfoList[i]));
    }


    for (size_t i = 0; i < mDeviceList.size(); i++)
    {
        OcDeviceInfo* Info = mDeviceList[i].Info;

        OcString DisplayName;

        DisplayName = Info->GetModelName();

        if (OcDeviceInfo::U3VDevice == Info->GetDeviceType())
        {
            //DisplayName += "[";
            //DisplayName += mDeviceList[i].Info->GetModelName();
            //DisplayName += "]";
            DisplayName += "[";
            DisplayName += mDeviceList[i].Info->GetSerialNumber();
            DisplayName += "]";
        }
        else if (OcDeviceInfo::GigeDevice == Info->GetDeviceType())
        {
            OcGigeDeviceInfo *GigeInfo = dynamic_cast<OcGigeDeviceInfo*>(Info);
            OcGigeDeviceInfo::NetworkConfig IPConfig;
            GigeInfo->GetDeviceNetworkConfig(IPConfig);
            DisplayName += "[Device IP:";
            DisplayName += IPConfig.IP;
            DisplayName += "]";
            DisplayName += "[Network IP:";
            GigeInfo->GetLocalNetworkConfig(IPConfig);
            DisplayName += IPConfig.IP;
            DisplayName += "]";
        }

        mDeviceList[i].ItemName = DisplayName.GetWchar();

        if (i >= mDevicePath.size())
        {
            OcString *Path = new OcString(Info->GetDevicePath());
            mDevicePath.push_back(Path);
        }
        else if (*mDevicePath[i] != Info->GetDevicePath())
        {
            *mDevicePath[i] = Info->GetDevicePath();
        }
        else
        {
            if (OcDeviceInfo::GigeDevice == Info->GetDeviceType())
            {
                mDeviceList[i].TreeItem = GigeChildItem;
                CString NowDisName = mDeviceTree.GetItemText(GigeChildItem);
                if (NowDisName != mDeviceList[i].ItemName)
                    mDeviceTree.SetItemText(GigeChildItem, mDeviceList[i].ItemName);
                GigeChildItem = mDeviceTree.GetNextItem(GigeChildItem, TVGN_NEXT);
            }
            else if (OcDeviceInfo::U3VDevice == Info->GetDeviceType())
            {
                mDeviceList[i].TreeItem = U3VChildItem;
                CString NowDisName = mDeviceTree.GetItemText(U3VChildItem);
                if (NowDisName != mDeviceList[i].ItemName)
                    mDeviceTree.SetItemText(U3VChildItem, mDeviceList[i].ItemName);
                U3VChildItem = mDeviceTree.GetNextItem(U3VChildItem, TVGN_NEXT);
            }
            continue;
        }

        if (OcDeviceInfo::GigeDevice == Info->GetDeviceType())
        {
            if (!GigeChildItem)
            {
                GigeChildItem = mDeviceTree.InsertItem(DisplayName.GetWchar(), 2, 2, mGige, TVI_LAST);
                mDeviceTree.Expand(mDeviceTree.GetParentItem(GigeChildItem), TVE_EXPAND);//展开节点
            }
            else
            {
                mDeviceTree.SetItemText(GigeChildItem, DisplayName.GetWchar());
            }

            mDeviceTree.SetItemData(GigeChildItem, i);

            mDeviceList[i].TreeItem = GigeChildItem;
            GigeChildItem = mDeviceTree.GetNextItem(GigeChildItem, TVGN_NEXT);
        }
        else if (OcDeviceInfo::U3VDevice == Info->GetDeviceType())
        {
            if (!U3VChildItem)
            {
                U3VChildItem = mDeviceTree.InsertItem(DisplayName.GetWchar(), 2, 2, mU3V, TVI_LAST);
                mDeviceTree.Expand(mDeviceTree.GetParentItem(U3VChildItem), TVE_EXPAND);//展开节点
            }
            else
            {
                mDeviceTree.SetItemText(U3VChildItem, DisplayName.GetWchar());
            }

            mDeviceTree.SetItemData(U3VChildItem, i);

            mDeviceList[i].TreeItem = U3VChildItem;
            U3VChildItem = mDeviceTree.GetNextItem(U3VChildItem, TVGN_NEXT);
        }

        if (mDeviceDisDlg->IsAutoConnect())
            mDeviceDisDlg->PostMessage(WM_DEVICEDISCOVERY);
    }

    for (auto iter = mDevicePath.begin() + mDeviceList.size(); iter != mDevicePath.end();)
    {
        delete *iter;
        iter = mDevicePath.erase(iter);
    }

    DeleteAllTree(GigeChildItem);
    DeleteAllTree(U3VChildItem);

    mDeviceListDlgMutex.unlock();
}

bool DeviceListDlg::SetSelTreeItem(OcDeviceInfo * Info)
{
    if (!IsWindow(this->m_hWnd))
        return false;

    mDeviceListDlgMutex.lock();

    if (!Info)
    {
        mDeviceTree.SelectItem(mRoot);
        mDeviceTree.SetFocus();
        mDeviceListDlgMutex.unlock();
        return false;
    }
    
    size_t i;
    for (i = 0; i < mDeviceList.size(); i++)
    {
        if (IsSameDevice(Info, mDeviceList[i].Info))
        {
            mDeviceTree.SelectItem(mDeviceList[i].TreeItem);
            break;
        }
    }

    if (i == mDeviceList.size())
        mDeviceTree.SelectItem(mRoot);

    mDeviceTree.SetFocus();
    
    mDeviceListDlgMutex.unlock();
    return true;
}

bool DeviceListDlg::CloneDeviceList(std::vector<DeviceStatus>& List)
{
    std::vector<DeviceStatus>().swap(List);
    mDeviceListDlgMutex.lock();
    for (size_t i = 0; i < mDeviceList.size(); i++)
    {
        DeviceStatus Status = mDeviceList[i];
        Status.Info = mDeviceList[i].Info->CloneDeviceInfo();
        List.push_back(Status);
    }
    mDeviceListDlgMutex.unlock();
    return true;
}

void DeviceListDlg::DestroyDeviceList(std::vector<DeviceStatus>& List)
{
    for (size_t i = 0; i < List.size(); i++)
    {
        SAFE_DELETE(List[i].Info);
    }
    std::vector<DeviceStatus>().swap(List);
}

void DeviceListDlg::OpenCrossNetworkSettingDlg()
{
    mDeviceCrossNetworkSetting.DoModal();
}

DeviceListDlg::DeviceStatus DeviceListDlg::GetStatus(OcDeviceInfo * Info)
{
    DeviceStatus Status;

    Status.Info = Info;

    if (Info->IsCanConnect())
    {
        Status.Status = CanConnect;
    }
    else
    {
        Status.Status = CanNotConnect;
    }

    for (size_t i = 0; i < mDeviceDisDlg->mWindowList.size(); i++)
    {
        if (!mDeviceDisDlg->mWindowList[i].Device)
            continue;
        OcDeviceInfo* TempInfo = mDeviceDisDlg->mWindowList[i].Device->GetDeviceInfo();
        if (*TempInfo == *Info)
        {
            Status.Status = Connecting;
            break;
        }
    }

    return Status;
}







void DeviceListDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 CDialog::OnPaint()
    mDeviceTree.RedrawWindow();
}


afx_msg LRESULT DeviceListDlg::OnGigedeviceforceip(WPARAM wParam, LPARAM lParam)
{
    OnDevicelistrefresh(NULL, NULL);
    return 0;
}


afx_msg LRESULT DeviceListDlg::OnDevicelistrefresh(WPARAM wParam, LPARAM lParam)
{
    if (!IsWindow(this->m_hWnd))
        return 0;
    mDeviceListDlgMutex.lock();
    SAFE_DELETE(mDeviceDiscovery);
    mDeviceDiscovery = new OcDeviceDiscovery();
    for (size_t i = 0; i < mDeviceList.size(); i++)
    {
        SAFE_DELETE(mDeviceList[i].Info);
    }
    std::vector<DeviceStatus>().swap(mDeviceList);
    mDeviceListDlgMutex.unlock();
    SetSelTreeItem(NULL);
    return 0;
}


