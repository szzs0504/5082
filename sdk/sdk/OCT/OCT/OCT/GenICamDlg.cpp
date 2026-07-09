// GenICamDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "OCT.h"
#include "GenICamDlg.h"
#include "afxdialogex.h"
#include "OCTDlg.h"


// GenICamDlg 对话框

IMPLEMENT_DYNAMIC(GenICamDlg, CDialog)

GenICamDlg::GenICamDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IDD_DIALOG_GENICAM_MENU, pParent)
{
    mParentWnd = pParent;
    mRootItem = NULL;
    mShowStartIndex = 0;
    mCurSelID = 0;
    OnInitFinish = false;
    mIsToopTipShow = false;

    mVisibility = OcGenINode::Guru;

    mItemBitMap = NULL;

    mGenICamPollingEnable = false;
    mStartThread = true;
    mConnectLost = false;
    mHandle = CreateThread(NULL, 0, GenICamPollingThreadHandle, this, 0, NULL);
}

GenICamDlg::~GenICamDlg()
{
    mStartThread = false;
    while (mHandle)
        Sleep(100);

    SAFE_DELETE(mRootItem);
    SAFE_DELETE(mItemBitMap);
}

void GenICamDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_STATIC_GENICAM_ITEMMAP, mItemMenuMap);
    DDX_Control(pDX, IDC_SCROLLBAR_GENICAM_ITEMMAP, mMapScrollBar);
    DDX_Control(pDX, IDC_EDIT_GENICAM_DESCRIPTION, mDescriptionEdit);
}



BEGIN_MESSAGE_MAP(GenICamDlg, CDialog)
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_WM_VSCROLL()
    ON_WM_LBUTTONDBLCLK()
    ON_MESSAGE(WM_USERREFRESHSTATE, &GenICamDlg::OnUserrefreshstate)
    ON_MESSAGE(WM_GENIPOLLINGREFRESH, &GenICamDlg::OnGenipollingrefresh)
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_BN_CLICKED(ID_GENICAM_ITEM, &GenICamDlg::OnButtonClick)
    ON_CBN_SELCHANGE(ID_GENICAM_ITEM, &GenICamDlg::OnButtonClick)
    ON_EN_SETFOCUS(IDC_EDIT_GENICAM_DESCRIPTION, &GenICamDlg::OnEnSetfocusEditGenicamDescription)
    ON_WM_DESTROY()
END_MESSAGE_MAP()


// GenICamDlg 消息处理程序


void GenICamDlg::CreateMenuMap(OcGenINode * Root)
{
    CreateItemTree(&mRootItem, Root, 0);
    RefreshItemMap();
    SetSelectID(0);
}

void GenICamDlg::IniParam()
{
    ModifyStyle(0, WS_CLIPCHILDREN);

    mUnSelectBrush.CreateSolidBrush(RGB(255, 255, 255));
    mSelectBrush.CreateSolidBrush(RGB(204, 232, 255));
    mItemPen.CreatePen(PS_SOLID, 1, RGB(220, 220, 220));

    COCTDlg * OctDlg = dynamic_cast<COCTDlg*>(AfxGetMainWnd());

    LOGFONT LogFont;
    OctDlg->mBaseFont->GetLogFont(&LogFont);

    mItemFont.CreateFontIndirect(&LogFont);

    LogFont.lfWeight = FW_BOLD;
    mCategoryFont.CreateFontIndirect(&LogFont);

    mFontHeight = OctDlg->mBaseFontHeight;
    mMapItemHeight = OctDlg->mBaseFontHeight + 2 * 2;

    mDescriptionEdit.SetFont(&mItemFont);

    SCROLLINFO si;
    mMapScrollBar.GetScrollInfo(&si);
    si.nPage = 1;
    mMapScrollBar.SetScrollInfo(&si);

    mToolTip.CreateEx(this, TTS_ALWAYSTIP);
    mToolTip.AddTool(this);
    mToolTip.SetMaxTipWidth(400);
    mToolTip.SetDelayTime(1000);
}

void GenICamDlg::CalcItemOnSize()
{
    CRect DlgRect;
    GetClientRect(DlgRect);
    CRect PicRect;
    CRect ScrollBarRect;
    mMapScrollBar.GetClientRect(ScrollBarRect);
    LONG DescHeight = DlgRect.Height() / 4;

    PicRect.top = DlgRect.top;
    PicRect.left = DlgRect.left;
    PicRect.right = DlgRect.right - ScrollBarRect.Width();
    PicRect.bottom = DlgRect.bottom - DescHeight;
    mMapItemNum = (PicRect.bottom - PicRect.top) / mMapItemHeight;
    PicRect.bottom = PicRect.top + mMapItemNum*mMapItemHeight;
    mItemMenuMap.MoveWindow(PicRect);

    CRect DescRect;
    DescRect.left = PicRect.left;
    DescRect.top = PicRect.bottom + 2;
    DescRect.right = DlgRect.right;
    DescRect.bottom = DlgRect.bottom;
    mDescriptionEdit.MoveWindow(DescRect);

    if (mShowStartIndex + mMapItemNum > (LONG)mItemMapList.size())
    {
        mShowStartIndex = (LONG)mItemMapList.size() - mMapItemNum;
    }

    mShowStartIndex = max(mShowStartIndex, 0);

    mMapItemWidth = PicRect.Width();

    ScrollBarRect.top = PicRect.top;
    ScrollBarRect.left = PicRect.right;
    ScrollBarRect.right = DlgRect.right;
    ScrollBarRect.bottom = PicRect.bottom;
    mMapScrollBar.MoveWindow(ScrollBarRect);

    SAFE_DELETE(mItemBitMap);
    mItemBitMap = new CBitmap();
    int Height = mMapItemHeight*(int)mItemMapList.size();
    if (Height < PicRect.Height())
        Height = PicRect.Height();
    CDC* dc = mItemMenuMap.GetDC();
    mItemBitMap->CreateCompatibleBitmap(dc, PicRect.Width(), Height);
    mItemMenuMap.ReleaseDC(dc);
}

void GenICamDlg::DrawBackGround()
{
    CDC *dc = GetDC();
    CRect DlgRect;
    GetClientRect(DlgRect);

    CBrush Brush(RGB(255, 255, 255));
    dc->SelectObject(Brush);
    CPen Pen(PS_SOLID, 1, RGB(255, 255, 255));
    dc->SelectObject(Pen);
    dc->Rectangle(DlgRect);
    Pen.DeleteObject();

    ReleaseDC(dc);
}

void GenICamDlg::CreateItemBitMap()
{
    CDC MyDC;
    CDC* dc = mItemMenuMap.GetDC();
    MyDC.CreateCompatibleDC(dc);
    CBitmap* OldBitMap = MyDC.SelectObject(mItemBitMap);

    CRect PicRect;
    mItemMenuMap.GetClientRect(PicRect);
    MyDC.SelectObject(mItemPen);
    MyDC.SelectObject(mUnSelectBrush);
    MyDC.Rectangle(PicRect);
    MyDC.SetBkMode(TRANSPARENT);

    LONG yIndex = mMapItemHeight;
    CRect ItemRect = PicRect;

    for (LONG i = 0; i < (LONG)mItemMapList.size(); i++)
    {
        ItemRect.top = PicRect.top + i*yIndex;
        ItemRect.bottom = ItemRect.top + mMapItemHeight + 1;
        mItemMapList[i]->MoveWindow(ItemRect, 0);
        mItemMapList[i]->RefreshItem(&MyDC, false);
        mItemMapList[i]->Draw(&MyDC);
    }

    MyDC.SelectObject(OldBitMap);
    MyDC.DeleteDC();
    mItemMenuMap.ReleaseDC(dc);
}

void GenICamDlg::SetConnectLostFlg(bool Lost)
{
    mConnectLost = Lost;
}

void GenICamDlg::SetGenICamPollingEnable(bool Enable)
{
    mGenICamPollingEnable = Enable;
}

void GenICamDlg::ItemBitMapPaint(bool DrawSelItem)
{
    CDC MyDC;

    CDC* pDC = mItemMenuMap.GetDC();
    MyDC.CreateCompatibleDC(pDC);
    CRect PicRect;
    mItemMenuMap.GetWindowRect(PicRect);
    MyDC.SelectObject(mItemBitMap);

    if (mRootItem)
    {
        mSelItemRect.left = PicRect.left;
        mSelItemRect.right = PicRect.left + mMapItemWidth;
        mSelItemRect.top = PicRect.top + (mCurSelID - mShowStartIndex)*mMapItemHeight;
        mSelItemRect.bottom = mSelItemRect.top + mMapItemHeight;

        ScreenToClient(mSelItemRect);
    }
    else
        mSelItemRect.SetRectEmpty();

    CRect DisRect(0, mShowStartIndex*mMapItemHeight, mMapItemWidth, (int)mItemMapList.size()*mMapItemHeight);
    if (DisRect.Height() > PicRect.Height())
    {
        DisRect.bottom = DisRect.top + PicRect.Height();
    }

    if (DrawSelItem || mCurSelID < mShowStartIndex || mCurSelID >= mShowStartIndex + mMapItemNum)
    {
        pDC->BitBlt(0, 0, PicRect.Width(), PicRect.Height(), &MyDC, DisRect.left, DisRect.top, SRCCOPY);
    }
    else
    {
        CRect SelRect(0, mCurSelID*mMapItemHeight, mMapItemWidth, (int)mItemMapList.size()*mMapItemHeight);
        SelRect.bottom = SelRect.top + mMapItemHeight;

        int Height = SelRect.top - DisRect.top;

        if (DisRect.top < SelRect.top)
            pDC->BitBlt(0, 0, PicRect.Width(), Height, &MyDC, DisRect.left, DisRect.top, SRCCOPY);

        Height += mMapItemHeight;

        if (DisRect.bottom > SelRect.bottom)
            pDC->BitBlt(0, Height, PicRect.Width(), PicRect.Height() - Height, &MyDC, DisRect.left, DisRect.top + Height, SRCCOPY);
    }

    MyDC.DeleteDC();
    mItemMenuMap.ReleaseDC(pDC);
}

void GenICamDlg::ItemPollingPaint(void)
{
    CDC MyDC;

    CDC* pDC = mItemMenuMap.GetDC();
    MyDC.CreateCompatibleDC(pDC);
    CRect PicRect;
    mItemMenuMap.GetClientRect(PicRect);
    MyDC.SelectObject(mItemBitMap);
    MyDC.SetBkMode(TRANSPARENT);

    int bakBkMode = pDC->SetBkMode(TRANSPARENT);

    for (size_t i = 0; i < mPollingItemList.size(); i++)
    {
        GenICamPollingItem* PollingItem = &mPollingItemList[i];
        if (PollingItem->ItemID < (uint32_t)mShowStartIndex || PollingItem->ItemID >= (uint32_t)(mShowStartIndex + mMapItemNum))
            continue;

        CRect ItemDisplayRect(0, (PollingItem->ItemID - mShowStartIndex)*mMapItemHeight
            , mMapItemWidth, (PollingItem->ItemID - mShowStartIndex + 1)*mMapItemHeight + 1);

        PollingItem->Item->Polling(&MyDC, pDC, ItemDisplayRect);
    }

    pDC->SetBkMode(bakBkMode);

    MyDC.DeleteDC();
    mItemMenuMap.ReleaseDC(pDC);
}

void GenICamDlg::ShowSelItemDlg()
{
    if ((size_t)mCurSelID >= mItemMapList.size())
        return;

    if (mCurSelID >= mShowStartIndex && mCurSelID < mShowStartIndex + mMapItemNum)
    {
        mItemMapList[mCurSelID]->ShowWindow(TRUE);
    }
    else
    {
        mItemMapList[mCurSelID]->ShowWindow(FALSE);
    }

}

void GenICamDlg::CreateItemTree(GenICamItem** RootItem, OcGenINode* Node, intptr_t LayerNum)
{
    OcGenINode::OcNodeType NodeType = Node->GetType();

    GenICamItem::ItemParam Param;
    Param.nID = ID_GENICAM_ITEM;
    Param.pDlgWnd = mParentWnd;
    Param.pParentWnd = this;
    Param.LayerNum = LayerNum;
    Param.SelectBrush = &mSelectBrush;
    Param.UnSelectBrush = &mUnSelectBrush;
    Param.Pen = &mItemPen;

    if (OcGenINode::Category == NodeType)
    {
        Param.Font = &mCategoryFont;
        *RootItem = GenICamItem::CreateGenICamItem(Node, Param);

        if (LayerNum <= 1)
            dynamic_cast<GenICamCateItem*>(*RootItem)->SetExpand(true);
        else
            dynamic_cast<GenICamCateItem*>(*RootItem)->SetExpand(false);

        OcGenICategory* CateNode = dynamic_cast<OcGenICategory*>(Node);
        OcGenINodeList NodeList;
        CateNode->GetFeaturesList(NodeList);
        GenICamItem* NewItem;
        for (size_t i = 0; i < NodeList.GetSize(); i++)
        {
            CreateItemTree(&NewItem, NodeList[i], LayerNum + 1);
            (*RootItem)->mIncudeItemList.push_back(NewItem);
        }
    }
    else
    {
        Param.Font = &mItemFont;
        *RootItem = GenICamItem::CreateGenICamItem(Node, Param);
    }
}

void GenICamDlg::RefreshItemMap(void)
{
    std::vector<GenICamItem*>().swap(mItemMapList);
    CreateItemMap(mRootItem);
    RefreshPollingItem();
    RefreshScroll();
}

void GenICamDlg::RefreshPollingItem(void)
{
    std::vector<GenICamPollingItem>().swap(mPollingItemList);
    OcGenINode* Node;

    for (uint32_t i = 0; i < mItemMapList.size(); i++)
    {
        Node = mItemMapList[i]->GetnGenINode();
        if (OcGenINode::NoCache == Node->GetCachingMode())
        {
            GenICamPollingItem PollItem;
            PollItem.Item = mItemMapList[i];
            PollItem.ItemID = i;
            PollItem.ItemName = Node->GetName();
            mPollingItemList.push_back(PollItem);
        }
    }
}

void GenICamDlg::CreateItemMap(GenICamItem* Item)
{
    if (0 != Item->GetLayerNum())
    {
        mItemMapList.push_back(Item);
    }

    for (size_t i = 0; i < Item->mIncudeItemList.size(); i++)
    {
        OcGenINode* GenINode = Item->mIncudeItemList[i]->GetnGenINode();
        if (!GenINode->IsVisible(mVisibility))
            continue;

        Item->mIncudeItemList[i]->mVisibleFlg = true;

        GenICamCateItem* CateItem = dynamic_cast<GenICamCateItem*>(Item->mIncudeItemList[i]);
        if (!CateItem)
        {
            mItemMapList.push_back(Item->mIncudeItemList[i]);
        }
        else if (CateItem->IsExpand())
        {
            CreateItemMap(Item->mIncudeItemList[i]);
        }
        else
        {
            mItemMapList.push_back(Item->mIncudeItemList[i]);
            CateItem->CloseSubItme();
        }
    }
}

void GenICamDlg::DrawItemMap(CDC *dc)
{
    if (!mItemMapList.size())
        return;

    if (mCurSelID >= mShowStartIndex && mCurSelID < mShowStartIndex + mMapItemNum)
    {
        CRect ItemRect;
        mItemMenuMap.GetClientRect(ItemRect);
        ItemRect.top += mCurSelID*mMapItemHeight;
        ItemRect.bottom = ItemRect.top + mMapItemHeight + 1;
        CRect CurRect;
        mItemMapList[mCurSelID]->MoveWindow(ItemRect, mShowStartIndex*mMapItemHeight, true);
        if (dc)
            mItemMapList[mCurSelID]->Draw(dc);
    }

    Invalidate();
}

void GenICamDlg::RefreshItmeParam(CDC* dc, bool ImposeFlg)
{
    for (size_t i = 0; i < mItemMapList.size(); i++)
    {
        mItemMapList[i]->RefreshItem(dc, ImposeFlg);
    }

    DrawItemMap(dc);
}

void GenICamDlg::SetSelectID(LONG NewID)
{
    if (NewID >= (LONG)mItemMapList.size())
        return;

    if (mCurSelID == NewID && mItemMapList[mCurSelID]->IsShow())
        return;

    CDC MyDC;
    CDC* pDC = mItemMenuMap.GetDC();
    MyDC.CreateCompatibleDC(pDC);
    CBitmap* OldBitMap = MyDC.SelectObject(mItemBitMap);

    MyDC.SetBkMode(TRANSPARENT);

    OcGenINode::OcNodeType Type = mItemMapList[mCurSelID]->GetNodeType();
    OcResult Result = OcResult::OK;
    bool ValueChanged = false;

    if (OcGenINode::Integer == Type || OcGenINode::Float == Type || OcGenINode::String == Type)
    {
        Result = mItemMapList[mCurSelID]->UpData();
        ValueChanged = mItemMapList[mCurSelID]->DriverValueChange();
    }

    if (Result.IsOK())
    {
        mItemMapList[mCurSelID]->SetFocus(false);
        mItemMapList[mCurSelID]->RefreshItem(&MyDC, true);
        mItemMapList[mCurSelID]->Draw(&MyDC);

        mCurSelID = NewID;

        mItemMapList[mCurSelID]->SetFocus(true);
        mItemMapList[mCurSelID]->Draw(&MyDC);
        mItemMapList[mCurSelID]->Description(mToolTipParam);
        RefreshDescriptiongEdit();
    }
    else
    {
        mItemMapList[mCurSelID]->RefreshItem(&MyDC, true);
        mItemMapList[mCurSelID]->Draw(&MyDC);
    }

    if (ValueChanged)
        RefreshItmeParam(&MyDC, false);

    MyDC.SelectObject(OldBitMap);
    MyDC.DeleteDC();
    mItemMenuMap.ReleaseDC(pDC);

    DrawItemMap();

    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("GenICam Updata Error"));
}

void GenICamDlg::RefreshScroll(void)
{
    LONG ScrollMax = (LONG)mItemMapList.size() - mMapItemNum;

    if (ScrollMax > 0)
    {
        mMapScrollBar.SetScrollRange(0, ScrollMax);
    }
    else
    {
        mMapScrollBar.SetScrollRange(0, 0);
        mShowStartIndex = 0;
    }
}

void GenICamDlg::GenICamUpData(void)
{
    CDC MyDC;
    CDC* pDC = mItemMenuMap.GetDC();
    MyDC.CreateCompatibleDC(pDC);
    CBitmap* OldBitMap = MyDC.SelectObject(mItemBitMap);
    MyDC.SetBkMode(TRANSPARENT);

    OcResult Result = mItemMapList[mCurSelID]->UpData();

    mItemMapList[mCurSelID]->RefreshItem(&MyDC, true);
    mItemMapList[mCurSelID]->Draw(&MyDC);
    RefreshItmeParam(&MyDC, false);

    MyDC.SelectObject(OldBitMap);
    mItemMenuMap.ReleaseDC(pDC);

    ItemBitMapPaint(false);

    if (Result.IsFail())
        CreateAttentionBox(Result.GetDetailDescription().GetWchar(), _T("GenICam Updata Error"));
}

void GenICamDlg::RefreshToolTip(CPoint & pt)
{
    if (mSelItemRect.PtInRect(pt))
    {
        mToolTip.Activate(TRUE);
        if (mIsToopTipShow)
            return;
        mToolTip.SetTitle(MB_OK, mToolTipParam.Title);
        mToolTip.UpdateTipText(mToolTipParam.Description, this);
        mIsToopTipShow = true;
    }
    else
    {
        mToolTip.Activate(FALSE);
        if (mIsToopTipShow)
            Invalidate();
        mIsToopTipShow = false;
        mToolTip.Pop();
    }
}

void GenICamDlg::RefreshDescriptiongEdit(void)
{
    mDescriptionEdit.SetWindowText(mToolTipParam.Title + _T("\r\n"));

    int Len = mDescriptionEdit.GetWindowTextLength();
    mDescriptionEdit.SetSel(Len, Len);//将插入光标放在最后

    mDescriptionEdit.ReplaceSel(mToolTipParam.Description + mToolTipParam.Detailed);

    mDescriptionEdit.SetSel(0, 0);
}

bool GenICamDlg::MouseWheel(MSG * pMsg)
{
    CRect Rect;
    mItemMenuMap.GetWindowRect(Rect);
    if (Rect.PtInRect(pMsg->pt))
    {
        int Pos, CurPos = mMapScrollBar.GetScrollPos();
        int iMin = 0, iMax = 0;
        mMapScrollBar.GetScrollRange(&iMin, &iMax);

        Pos = CurPos - GET_WHEEL_DELTA_WPARAM(pMsg->wParam) * 3 / 120;
        Pos = max(Pos, iMin);
        Pos = min(Pos, iMax);
        if (Pos != CurPos)
        {
            mMapScrollBar.SetScrollPos(Pos);
            mShowStartIndex = Pos;
            DrawItemMap();
        }

        return true;
    }

    return false;
}

DWORD GenICamDlg::GenICamPollingThreadHandle(LPVOID lpParam)
{
    GenICamDlg* mThis = (GenICamDlg*)lpParam;
    DWORD LastTime = GetTickCount();

    while (mThis->mStartThread)
    {
        if (mThis->mGenICamPollingEnable && !mThis->mConnectLost)
        {
            if ((uint32_t)abs((int32_t)(GetTickCount() - LastTime)) > 1000)
            {
                LastTime = GetTickCount();
                if (IsWindow(mThis->GetSafeHwnd()))
                {
                    MSG msg;
                    if (!PeekMessage(&msg, mThis->GetSafeHwnd(), WM_GENIPOLLINGREFRESH, WM_GENIPOLLINGREFRESH, PM_NOREMOVE))
                        mThis->PostMessage(WM_GENIPOLLINGREFRESH);
                }
            }
        }

        Sleep(100);
    }

    mThis->mHandle = NULL;
    return 0;
}

BOOL GenICamDlg::OnInitDialog()
{
    __super::OnInitDialog();

    // TODO:  在此添加额外的初始化

    IniParam();
    CalcItemOnSize();
    OnInitFinish = true;

    return TRUE;  // return TRUE unless you set the focus to a control
                  // 异常: OCX 属性页应返回 FALSE
}


void GenICamDlg::OnSize(UINT nType, int cx, int cy)
{
    __super::OnSize(nType, cx, cy);

    // TODO: 在此处添加消息处理程序代码
    if (nType == SIZE_RESTORED || nType == SIZE_MAXIMIZED)//窗体大小发生变动。处理函数resize
    {
        if (!OnInitFinish)
        {
            return;
        }
        CalcItemOnSize();
        CreateItemBitMap();
        DrawItemMap();
        RefreshScroll();

        //Invalidate();
        mMapScrollBar.Invalidate();
        mDescriptionEdit.Invalidate();
    }
}


void GenICamDlg::OnPaint()
{
    CPaintDC dc(this); // device context for painting
                       // TODO: 在此处添加消息处理程序代码
                       // 不为绘图消息调用 __super::OnPaint()
    DrawBackGround();
    mMapScrollBar.RedrawWindow();
    mDescriptionEdit.RedrawWindow();

    ItemBitMapPaint();
    ShowSelItemDlg();
}


void GenICamDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    int iPos = nPos;
    int CurPos = pScrollBar->GetScrollPos();
    int iMin = 0, iMax = 0;
    pScrollBar->GetScrollRange(&iMin, &iMax);

    switch (nSBCode)
    {
    case SB_THUMBTRACK://拖动滑块
        iPos = max(iPos, iMin);
        iPos = min(iPos, iMax);
        pScrollBar->SetScrollPos(iPos, FALSE);
        if (mShowStartIndex != iPos)
        {
            mShowStartIndex = iPos;
            DrawItemMap();
        }
        break;

    case SB_LINEUP://点击上边的箭头
        if (CurPos > iMin)
        {
            pScrollBar->SetScrollPos(CurPos - 1, TRUE);
            mShowStartIndex = CurPos - 1;
            DrawItemMap();
        }
        break;

    case SB_LINEDOWN://点击下边的箭头
        if (CurPos < iMax)
        {
            pScrollBar->SetScrollPos(CurPos + 1, TRUE);
            mShowStartIndex = CurPos + 1;
            DrawItemMap();
        }
        break;

    case SB_PAGEUP://点击滚动条上方空白
        if (CurPos - 3 > iMin)
        {
            pScrollBar->SetScrollPos(CurPos - 3, TRUE);
            mShowStartIndex = CurPos - 3;
            DrawItemMap();
        }
        else
        {
            pScrollBar->SetScrollPos(iMin, TRUE);
            mShowStartIndex = iMin;
            DrawItemMap();
        }
        break;

    case SB_PAGEDOWN://点击滚动条下方空白
        if (CurPos + 3 < iMax)
        {
            pScrollBar->SetScrollPos(CurPos + 3, TRUE);
            mShowStartIndex = CurPos + 3;
            DrawItemMap();
        }
        else
        {
            pScrollBar->SetScrollPos(iMax, TRUE);
            mShowStartIndex = iMax;
            DrawItemMap();
        }
        break;

    default:
        break;
    }

    __super::OnVScroll(nSBCode, nPos, pScrollBar);
}


BOOL GenICamDlg::PreTranslateMessage(MSG* pMsg)
{
    // TODO: 在此添加专用代码和/或调用基类
    if (mToolTip.m_hWnd != NULL)
    {
        CPoint LBut;
        GetCursorPos(&LBut);
        ScreenToClient(&LBut);

        if (mSelItemRect.PtInRect(LBut))
            mToolTip.RelayEvent(pMsg);
    }

    if (WM_MOUSEWHEEL == pMsg->message)
    {
        if (MouseWheel(pMsg))
            return TRUE;
    }
    else if (VK_RETURN == pMsg->wParam)
    {
        CWnd* pWnd = GetFocus();
        if (pWnd->GetDlgCtrlID() == ID_GENICAM_ITEM)
        {
            GenICamUpData();
        }
        return TRUE;
    }

    return __super::PreTranslateMessage(pMsg);
}


void GenICamDlg::OnLButtonDblClk(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    CPoint LBut = point;
    ClientToScreen(&LBut);
    mItemMenuMap.ScreenToClient(&LBut);
    CRect MenuItmeRect;
    mItemMenuMap.GetClientRect(MenuItmeRect);

    if (MenuItmeRect.PtInRect(LBut))
    {
        if (mCurSelID >= (LONG)mItemMapList.size())
            return;
        GenICamCateItem* CateItme = dynamic_cast<GenICamCateItem*>(mItemMapList[mCurSelID]);
        if (CateItme)
        {
            CateItme->SetExpand(!CateItme->IsExpand());
            RefreshItemMap();
            PostMessage(WM_SIZE);
        }
    }
    __super::OnLButtonDblClk(nFlags, point);
}


afx_msg LRESULT GenICamDlg::OnUserrefreshstate(WPARAM wParam, LPARAM lParam)
{
    CDC MyDC;
    CDC* pDC = mItemMenuMap.GetDC();
    MyDC.CreateCompatibleDC(pDC);
    CBitmap* OldBitMap = MyDC.SelectObject(mItemBitMap);
    MyDC.SetBkMode(TRANSPARENT);

    RefreshItmeParam(&MyDC, false);

    MyDC.SelectObject(OldBitMap);

    ItemBitMapPaint(true);

    mItemMenuMap.ReleaseDC(pDC);
    return 0;
}


afx_msg LRESULT GenICamDlg::OnGenipollingrefresh(WPARAM wParam, LPARAM lParam)
{
    ItemPollingPaint();
    return 0;
}


void GenICamDlg::OnMouseMove(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    RefreshToolTip(point);
    __super::OnMouseMove(nFlags, point);
}


void GenICamDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
    // TODO: 在此添加消息处理程序代码和/或调用默认值
    CPoint LBut;
    GetCursorPos(&LBut);

    //ClientToScreen(&LBut);
    mItemMenuMap.ScreenToClient(&LBut);
    CRect MenuItmeRect;
    mItemMenuMap.GetClientRect(MenuItmeRect);

    if (MenuItmeRect.PtInRect(LBut))
    {
        SetSelectID(LBut.y / mMapItemHeight + mShowStartIndex);
        if (IsWindow(GetSafeHwnd()))
            SetFocus();
        else
            return;
    }

    __super::OnLButtonDown(nFlags, point);
}

void GenICamDlg::OnButtonClick()
{
    GenICamUpData();
}

void GenICamDlg::OnEnSetfocusEditGenicamDescription()
{
    ::SendMessage(mDescriptionEdit.GetSafeHwnd(), WM_KILLFOCUS, NULL, NULL);
}


void GenICamDlg::OnDestroy()
{
    CloseAllAttentiongDlg();

    __super::OnDestroy();

    // TODO: 在此处添加消息处理程序代码
}
