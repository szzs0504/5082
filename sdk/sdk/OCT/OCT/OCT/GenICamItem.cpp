#include "stdafx.h"
#include "GenICamItem.h"


GenICamItem::GenICamItem(OcGenINode *Node, ItemParam &Param)
{
    mNode = Node;
    mDlgWnd = Param.pDlgWnd;
    mParentWnd = Param.pParentWnd;
    mID = Param.nID;
    mLayerNum = Param.LayerNum;
    mSelectBrush = Param.SelectBrush;
    mUnSelectBrush = Param.UnSelectBrush;
    mFont = Param.Font;
    mPen = Param.Pen;
    mFocusFlg = false;
    mVisibleFlg = false;
    mEnableFlg = IsEnable();
    mCurValueString = mNode->ToString();
    mValueChange = false;
    mValueHeaderSpace = _T(" ");

    mNodeName = Node->GetName().GetWchar();
    mItemRect.SetRectEmpty();
    std::vector<GenICamItem*>().swap(mIncudeItemList);
}


GenICamItem::~GenICamItem()
{
    DestoryItems(this);
    std::vector<GenICamItem*>().swap(mIncudeItemList);
}

GenICamItem * GenICamItem::CreateGenICamItem(OcGenINode * Node, ItemParam &Param)
{
    OcGenINode::OcNodeType Type = Node->GetType();
    GenICamItem* Item = NULL;

    if (OcGenINode::Integer == Type)
    {
        Item = new GenICamIntItem(Node, Param);
    }
    else if (OcGenINode::Boolean == Type)
    {
        Item = new GenICamBooleanItem(Node, Param);
    }
    else if (OcGenINode::Command == Type)
    {
        Item = new GenICamCommandItem(Node, Param);
    }
    else if (OcGenINode::Float == Type)
    {
        Item = new GenICamFloatItem(Node, Param);
    }
    else if (OcGenINode::String == Type)
    {
        Item = new GenICamStringItem(Node, Param);
    }
    else if (OcGenINode::Register == Type)
    {
        Item = new GenICamRegisterItem(Node, Param);
    }
    else if (OcGenINode::Category == Type)
    {
        Item = new GenICamCateItem(Node, Param);
    }
    else if (OcGenINode::Enumeration == Type)
    {
        Item = new GenICamEnumItem(Node, Param);
    }
    else
    {
        Item = new GenICamRegisterItem(Node, Param);
    }

    return Item;
}

OcGenINode * GenICamItem::GetnGenINode()
{
    return mNode;
}

OcGenINode::OcNodeType GenICamItem::GetNodeType()
{
    return mNode->GetType();
}

intptr_t GenICamItem::GetLayerNum()
{
    return mLayerNum;
}

void GenICamItem::Draw(CDC * dc)
{
    Draw(dc, mItemRect);
}

void GenICamItem::Draw(CDC * dc, CRect & rect)
{
    if (!mVisibleFlg)
        return;

    if (dc->GetCurrentPen() != mPen)
        dc->SelectObject(mPen);
    if (dc->GetCurrentFont() != mFont)
        dc->SelectObject(mFont);

    CBrush* Brush;
    if (mFocusFlg)
        Brush = mSelectBrush;
    else
        Brush = mUnSelectBrush;

    if (dc->GetCurrentBrush() != Brush)
        dc->SelectObject(Brush);

    if (dc->GetTextColor() != RGB(0, 0, 0))
        dc->SetTextColor(RGB(0, 0, 0));
    CRect DisRect = rect;
    dc->Rectangle(DisRect);
    DisRect.left += (LONG)(mLayerNum - 1) * 20;
    
    CString DisplayName = mNode->GetDisplayName().GetWchar();
    if (DisplayName.IsEmpty())
        dc->DrawText(mNodeName, DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
    else
        dc->DrawText(DisplayName, DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
    
    if (!mEnableFlg)
        if (dc->GetTextColor() != RGB(128, 128, 128))
            dc->SetTextColor(RGB(128, 128, 128));
}

void GenICamItem::DescriptionTitle(ToolTipParam & ToolTip)
{
    ToolTip.Detailed = _T("");
    ToolTip.Title = mNode->GetDisplayName().GetWchar();
    ToolTip.Title += _T("  [") + mNodeType + _T("]");
    ToolTip.Description = mNode->GetDescription().GetChar();
    ToolTip.Description += _T("\r\n\r\n");
}

void GenICamItem::DescriptionFeature(ToolTipParam & ToolTip)
{
    ToolTip.Description += _T("Feature Name: ");
    ToolTip.Description += mNode->GetName().GetWchar();
    ToolTip.Description += _T("\r\n");

    ToolTip.Description += _T("Name Space: ");
    OcGenINode::OcNameSpace NameSpace = mNode->GetNameSpace();
    if (OcGenINode::Standard == NameSpace)
        ToolTip.Description += _T("Standard\r\n");
    else if (OcGenINode::Custom == NameSpace)
        ToolTip.Description += _T("Custom\r\n");
    else
        ToolTip.Description += _T("Unknown Name Space\r\n");

    ToolTip.Description += _T("Access Mode: ");
    OcGenINode::OcAccessMode AccMode = mNode->GetAccessMode();
    if (OcGenINode::NI == AccMode)
        ToolTip.Description += _T("Not implemented\r\n");
    else if (OcGenINode::NA == AccMode)
        ToolTip.Description += _T("Not available\r\n");
    else if (OcGenINode::WO == AccMode)
        ToolTip.Description += _T("Write Only\r\n");
    else if (OcGenINode::RO == AccMode)
        ToolTip.Description += _T("Read Only\r\n");
    else if (OcGenINode::RW == AccMode)
        ToolTip.Description += _T("Read and Write\r\n");
    else
        ToolTip.Description += _T("Undefined Acces Mode\r\n");

    ToolTip.Description += _T("Visibility: ");
    OcGenINode::OcVisibility Visibility = mNode->GetVisibility();
    if (OcGenINode::Beginner == Visibility)
        ToolTip.Description += _T("Beginner\r\n");
    else if (OcGenINode::Expert == Visibility)
        ToolTip.Description += _T("Expert\r\n");
    else if (OcGenINode::Guru == Visibility)
        ToolTip.Description += _T("Guru\r\n");
    else if (OcGenINode::Invisible == Visibility)
        ToolTip.Description += _T("Invisible\r\n");
    else
        ToolTip.Description += _T("Undefined Visibility\r\n");

}

void GenICamItem::MoveWindow(CRect & rect, LONG HeightOffset, bool DlgMove)
{
    mItemRect = rect;

    if (DlgMove)
        MFCItem::MoveWindow(rect, HeightOffset);
}

//BOOL GenICamItem::ShowWindow(int nCmdShow)
//{
//    mShowFlg = nCmdShow ? true : false;
//    for (size_t i = 0; i < mFeatureItemList.size(); i++)
//    {
//        mFeatureItemList[i]->ShowWindow(nCmdShow);
//        mFeatureItemList[i]->RedrawWindow();
//    }
//    return TRUE;
//}

void GenICamItem::SetFocus(bool Focus)
{
    //RefreshItem(NULL, true);
    mFocusFlg = Focus;
    if (Focus)
        Create();
    else
        Destroy();
}

bool GenICamItem::RefreshItem(CDC* dc, bool ImposeFlg)
{
    if (!RefreshCheck(ImposeFlg))
        return false;

    if (dc)
        Draw(dc, mItemRect);

    for (size_t i = 0; i < mMFCItemList.size(); i++)
    {
        mMFCItemList[i]->EnableWindow(mEnableFlg);
    }

    return true;
}

OcResult GenICamItem::UpData()
{
    if (!IsCreate())
        return OcResult::OK;

    if (!IsEnable())
        return OcResult::OK;

    OcString DeviceValue = mNode->ToString();
    CString PcValue;
    mMFCItemList[0]->GetWindowText(PcValue);
    OcResult Result = OcResult::OK;
    if (DeviceValue != PcValue.GetBuffer())
    {
        Result = mNode->FromString(OcString(PcValue.GetBuffer()));
        if (Result.IsOK())
            mValueChange = true;
    }

    return Result;
}

void GenICamItem::Polling(CDC * BmpDC, CDC * DisplayDC, CRect & DisplayRect)
{
    if (IsCreate() && IsEnable())
        return;

    bool Refresh = RefreshItem(BmpDC, false);

    if (!IsCreate() && Refresh)
        Draw(DisplayDC, DisplayRect);
}

bool GenICamItem::DriverValueChange(bool ClearFlag)
{
    bool Changed = mValueChange;
    if (ClearFlag)
        mValueChange = false;
    return Changed;
}

void GenICamItem::Description(ToolTipParam & ToolTip)
{
    DescriptionTitle(ToolTip);
    DescriptionFeature(ToolTip);
}

//BOOL GenICamItem::IsShow()
//{
//    return mShowFlg;
//}

bool GenICamItem::Create()
{
    for (size_t i = 0; i < mMFCItemList.size(); i++)
    {
        mMFCItemList[i]->SetFont(mFont);
    }
    RefreshItem(NULL, true);
    return true;
}

bool GenICamItem::IsEnable()
{
    if (mNode->IsWritable())
        return true;
    else
        return false;
}

bool GenICamItem::RefreshCheck(bool ImposeFlg)
{
    bool EnableFlg = IsEnable();
    if (EnableFlg != mEnableFlg)
    {
        mEnableFlg = EnableFlg;
        mCurValueString = mNode->ToString();
        return true;
    }

    if (IsCreate() && mMFCItemList[0]->IsWindowEnabled() != (BOOL)IsEnable())
    {
        mCurValueString = mNode->ToString();
        return true;
    }

    if (IsDataInvalid(ImposeFlg))
        return true;

    return false;
}

bool GenICamItem::IsDataInvalid(bool ImposeFlg)
{
    if (!mNode->IsReadable())
        return false;

    OcString CurString = mNode->ToString();
    if (ImposeFlg || CurString != mCurValueString)
    {
        mCurValueString = CurString;
        return true;
    }
    
    return false;
}

void GenICamItem::DestoryItems(GenICamItem * Item)
{
    for (size_t i = 0; i < Item->mIncudeItemList.size(); i++)
    {
        DestoryItems(Item->mIncudeItemList[i]);
        delete Item->mIncudeItemList[i];
    }
    std::vector<GenICamItem*>().swap(Item->mIncudeItemList);
}

GenICamIntItem::GenICamIntItem(OcGenINode * Node, ItemParam &Param)
    : GenICamItem(Node, Param)
{
    mNodeType = _T("Integer");
    mIntNode = dynamic_cast<OcGenIInteger*>(mNode);
}

GenICamIntItem::~GenICamIntItem()
{
}

bool GenICamIntItem::Create()
{
    CEdit* Edit = new CEdit;
    Edit->Create(WS_CHILD, CRect(0, 0, 100, 100), mParentWnd, mID);
    mMFCItemList.push_back(Edit);
    //Edit->ModifyStyle(0, ES_NUMBER);
    return GenICamItem::Create();
}

void GenICamIntItem::Draw(CDC * dc, CRect & rect)
{
    GenICamItem::Draw(dc, rect);

    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);
    if (mNode->IsReadable())
    {
        dc->DrawText(mValueHeaderSpace+mCurValueString.GetWchar(), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);

        if (IsCreate())
            mMFCItemList[0]->SetWindowTextW(mCurValueString.GetWchar());
    }
}

void GenICamIntItem::SetFocus(bool Focus)
{
    GenICamItem::SetFocus(Focus);
}

void GenICamIntItem::Description(ToolTipParam & ToolTip)
{
    DescriptionTitle(ToolTip);

    CString Temp;
    Temp.Format(_T("Min: %d\r\n"), mIntNode->GetMin());
    ToolTip.Description += Temp;
    Temp.Format(_T("Max: %d\r\n"), mIntNode->GetMax());
    ToolTip.Description += Temp;
    Temp.Format(_T("Inc: %d\r\n"), mIntNode->GetInc());
    ToolTip.Description += Temp;

    ToolTip.Description += _T("Representation: ");
    OcGenINode::OcRepresentation Representation;
    OcResult Result = mIntNode->GetRepresentation(Representation);
    if (Result.IsOK())
    {
        if (OcGenINode::Linear == Representation)
            ToolTip.Description += _T("Linear\r\n");
        else if (OcGenINode::Logarithmic == Representation)
            ToolTip.Description += _T("Logarithmic\r\n");
        else if (OcGenINode::BooleanCheckbox == Representation)
            ToolTip.Description += _T("Boolean Checkbox\r\n");
        else if (OcGenINode::PureNumber == Representation)
            ToolTip.Description += _T("Pure Number\r\n");
        else if (OcGenINode::HexNumber == Representation)
            ToolTip.Description += _T("Hex Number\r\n");
        else if (OcGenINode::IPV4Address == Representation)
            ToolTip.Description += _T("IPV4 Address\r\n");
        else if (OcGenINode::MACAddress == Representation)
            ToolTip.Description += _T("MAC Address\r\n");
        else
            ToolTip.Description += _T("Unknown Representation\r\n");
    }

    ToolTip.Description += _T("\r\n");

    DescriptionFeature(ToolTip);
}

GenICamCateItem::GenICamCateItem(OcGenINode * Node, ItemParam &Param)
    : GenICamItem(Node, Param)
{
    mExpandFlg = true;
    mNodeType = _T("Category");
}

GenICamCateItem::~GenICamCateItem()
{
}

bool GenICamCateItem::RefreshItem(CDC * dc, bool ImposeFlg)
{
    return false;
}

void GenICamCateItem::SetExpand(bool OnOff)
{
    mExpandFlg = OnOff;
}

bool GenICamCateItem::IsExpand()
{
    return mExpandFlg;
}

OcResult GenICamCateItem::UpData()
{
    return OcResult::OK;
}

void GenICamCateItem::CloseSubItme()
{
    CloseCateItme(this);
}

void GenICamCateItem::Polling(CDC * BmpDC, CDC * DisplayDC, CRect & DisplayRect)
{
}

void GenICamCateItem::CloseCateItme(GenICamCateItem *CateItem)
{
    for (size_t i = 0; i < CateItem->mIncudeItemList.size(); i++)
    {
        GenICamCateItem* Item = dynamic_cast<GenICamCateItem*>(CateItem->mIncudeItemList[i]);
        if (Item)
            CloseCateItme(Item);
        CateItem->mIncudeItemList[i]->mVisibleFlg = false;
    }
}

bool GenICamCateItem::IsDataInvalid(bool ImposeFlg)
{
    return false;
}

GenICamBooleanItem::GenICamBooleanItem(OcGenINode * Node, ItemParam & Param)
    : GenICamItem(Node, Param)
{
    mBoolReg = dynamic_cast<OcGenIBoolean*>(mNode);
    mBoolReg->GetValue(mCurValue);
    mNodeType = _T("Boolean");
}

GenICamBooleanItem::~GenICamBooleanItem()
{
}

bool GenICamBooleanItem::Create()
{
    CComboBox* Box = new CComboBox;
    Box->Create(WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST, CRect(0, 0, 100, 100), mParentWnd, mID);
    mMFCItemList.push_back(Box);

    Box->ResetContent();
    Box->InsertString(0, _T("FALSE"));
    Box->InsertString(1, _T("TRUE"));
    return GenICamItem::Create();
}

void GenICamBooleanItem::Draw(CDC * dc, CRect &rect)
{
    GenICamItem::Draw(dc, rect);

    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);
    if (mNode->IsReadable())
    {
        if (!mCurValue)
            dc->DrawText(mValueHeaderSpace + _T("FALSE"), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
        else
            dc->DrawText(mValueHeaderSpace + _T("TRUE"), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);

        if (IsCreate())
            dynamic_cast<CComboBox*>(mMFCItemList[0])->SetCurSel(mCurValue);
    }
}

bool GenICamBooleanItem::IsDataInvalid(bool ImposeFlg)
{
    if (!mNode->IsReadable())
        return false;

    bool CurValue;
    mBoolReg->GetValue(CurValue);

    if (ImposeFlg || mCurValue != CurValue)
    {
        mCurValue = CurValue;
        return true;
    }

    return false;
}

OcResult GenICamBooleanItem::UpData()
{
    if (!IsCreate())
        return OcResult::OK;

    if (!IsEnable())
        return OcResult::OK;

    LONG PcValue;
    PcValue = dynamic_cast<CComboBox*>(mMFCItemList[0])->GetCurSel();
    bool DeviceValue;
    mBoolReg->GetValue(DeviceValue);
    OcResult Result = OcResult::OK;
    if ((LONG)DeviceValue != PcValue)
    {
        Result = mBoolReg->SetValue((bool)(PcValue & 0x01));
        if (Result.IsOK())
            mValueChange = true;
    }

    return Result;
}

GenICamCommandItem::GenICamCommandItem(OcGenINode * Node, ItemParam & Param)
    : GenICamItem(Node, Param)
{
    mNodeType = _T("Command");
}

GenICamCommandItem::~GenICamCommandItem()
{
}

bool GenICamCommandItem::Create()
{
    CButton* Button = new CButton;
    Button->Create(_T("Execute"), WS_CHILD | BS_PUSHBUTTON, CRect(0, 0, 100, 100), mParentWnd, mID);
    mMFCItemList.push_back(Button);
    //Button->ModifyStyleEx(0, DS_MODALFRAME);
    //long   lStyle = GetWindowLong(Button->GetSafeHwnd(), GWL_EXSTYLE);
    //SetWindowLong(Button->GetSafeHwnd(), GWL_EXSTYLE, lStyle | WS_EX_DLGMODALFRAME);
    return GenICamItem::Create();
}

void GenICamCommandItem::Draw(CDC * dc, CRect &rect)
{
    GenICamItem::Draw(dc, rect);
    
    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);
    dc->DrawText(_T("Execute"), DisRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
}

OcResult GenICamCommandItem::UpData()
{
    if (!IsCreate())
        return OcResult::OK;

    if (!IsEnable())
        return OcResult::OK;

    if (mNode->GetName() == "AcquisitionStart")
    {
        mDlgWnd->PostMessage(WM_ACQUISITIONSTART);
        return OcResult::OK;
    }
    else if (mNode->GetName() == "AcquisitionStop")
    {
        mDlgWnd->PostMessage(WM_ACQUISITIONSTOP);
        return OcResult::OK;
    }

    OcGenICommand* Cmd = dynamic_cast<OcGenICommand*>(mNode);
    OcResult Result = Cmd->Execute();
    if (Result.IsFail())
        return Result;

    bool Done;
    Result = Cmd->IsDone(Done);
    if (Result.IsFail())
        return Result;

    if (!Done)
        return OcResult(OcResult::GENICAM_ERROR, "Command is not done.");

    return OcResult::OK;
}

void GenICamCommandItem::Polling(CDC * BmpDC, CDC * DisplayDC, CRect & DisplayRect)
{
}

bool GenICamCommandItem::IsDataInvalid(bool ImposeFlg)
{
    return false;
}

GenICamFloatItem::GenICamFloatItem(OcGenINode * Node, ItemParam & Param)
    : GenICamItem(Node, Param)
{
    OcGenIFloat* FloatNode = dynamic_cast<OcGenIFloat*>(mNode);
    mUnitName = FloatNode->GetUnit().GetWchar();
    //rect.right = (LONG)mUnitItem->GetDC()->GetTextExtent(UnitName, (int)UnitName.GetLength()).cx+8;
    CDC* dc = mParentWnd->GetDC();
    mUnitLenght = dc->GetTextExtent(mUnitName, (int)mUnitName.GetLength()).cx + 8;
    mParentWnd->ReleaseDC(dc);

    mNodeType = _T("Float");
    mNodeFloat = dynamic_cast<OcGenIFloat*>(mNode);
}

GenICamFloatItem::~GenICamFloatItem()
{
}

bool GenICamFloatItem::Create()
{
    CEdit* Edit = new CEdit;
    Edit->Create(WS_CHILD, CRect(0, 0, 100, 100), mParentWnd, mID);
    mMFCItemList.push_back(Edit);

    return GenICamItem::Create();
}

void GenICamFloatItem::Draw(CDC * dc, CRect & rect)
{
    GenICamItem::Draw(dc, rect);
    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);

    if (mNode->IsReadable())
    {
        DisRect.right = rect.right - mUnitLenght;
        dc->DrawText(mValueHeaderSpace + mCurValueString.GetWchar(), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
        DisRect.left = rect.right - mUnitLenght;
        DisRect.right = rect.right;
        dc->DrawText(mUnitName, DisRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);

        if (IsCreate())
            mMFCItemList[0]->SetWindowText(mCurValueString.GetWchar());
    }
}

void GenICamFloatItem::MoveWindow(CRect &rect, LONG HeightOffset, bool DlgMove)
{
    //GenICamItem::MoveWindow(rect, HeightOffset);
    mItemRect = rect;
    if (IsCreate() && DlgMove)
    {
        CRect FeatureRect(rect.left + rect.Width() / 2, rect.top - HeightOffset, rect.right - mUnitLenght, rect.bottom - HeightOffset);
        mMFCItemList[0]->MoveWindow(FeatureRect);
    }
}

void GenICamFloatItem::SetFocus(bool Focus)
{
    GenICamItem::SetFocus(Focus);
}

void GenICamFloatItem::Description(ToolTipParam & ToolTip)
{
    DescriptionTitle(ToolTip);

    CString Temp;
    Temp.Format(_T("Min: %.02e\r\n"), mNodeFloat->GetMin());
    ToolTip.Description += Temp;
    Temp.Format(_T("Max: %.02e\r\n"), mNodeFloat->GetMax());
    ToolTip.Description += Temp;
    Temp.Format(_T("Inc: %.02f\r\n"), mNodeFloat->GetInc());
    ToolTip.Description += Temp;
    Temp.Format(_T("Unit: %s\r\n"), mNodeFloat->GetUnit().GetWchar());
    ToolTip.Description += Temp;

    ToolTip.Description += _T("Representation: ");
    OcGenINode::OcRepresentation Representation;
    OcResult Result = mNodeFloat->GetRepresentation(Representation);
    if (Result.IsOK())
    {
        if (OcGenINode::Linear == Representation)
            ToolTip.Description += _T("Linear\r\n");
        else if (OcGenINode::Logarithmic == Representation)
            ToolTip.Description += _T("Logarithmic\r\n");
        else if (OcGenINode::BooleanCheckbox == Representation)
            ToolTip.Description += _T("Boolean Checkbox\r\n");
        else if (OcGenINode::PureNumber == Representation)
            ToolTip.Description += _T("Pure Number\r\n");
        else if (OcGenINode::HexNumber == Representation)
            ToolTip.Description += _T("Hex Number\r\n");
        else if (OcGenINode::IPV4Address == Representation)
            ToolTip.Description += _T("IPV4 Address\r\n");
        else if (OcGenINode::MACAddress == Representation)
            ToolTip.Description += _T("MAC Address\r\n");
        else
            ToolTip.Description += _T("Unknown Representation\r\n");
    }

    ToolTip.Description += _T("\r\n");

    DescriptionFeature(ToolTip);
}

GenICamStringItem::GenICamStringItem(OcGenINode * Node, ItemParam & Param)
    : GenICamItem(Node, Param)
{
    mNodeType = _T("String");
    mNodeString = dynamic_cast<OcGenIString*>(mNode);
}

GenICamStringItem::~GenICamStringItem()
{
}

bool GenICamStringItem::Create()
{
    CEdit* Edit = new CEdit;
    Edit->Create(WS_CHILD, CRect(0, 0, 100, 100), mParentWnd, mID);
    mMFCItemList.push_back(Edit);
    return GenICamItem::Create();
}

void GenICamStringItem::Draw(CDC * dc, CRect &rect)
{
    GenICamItem::Draw(dc, rect);
    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);
    if (mNode->IsReadable())
    {
        dc->DrawText(mValueHeaderSpace + mCurValueString.GetWchar(), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);

        if (IsCreate())
            mMFCItemList[0]->SetWindowText(mCurValueString.GetWchar());
    }

}

void GenICamStringItem::SetFocus(bool Focus)
{
    GenICamItem::SetFocus(Focus);
}

void GenICamStringItem::Description(ToolTipParam & ToolTip)
{
    DescriptionTitle(ToolTip);

    CString Temp;
    Temp.Format(_T("Max Length: %d Bytes\r\n\r\n"), mNodeString->GetMaxLength());
    ToolTip.Description += Temp;

    DescriptionFeature(ToolTip);
}

GenICamRegisterItem::GenICamRegisterItem(OcGenINode *Node, ItemParam &Param)
    : GenICamItem(Node, Param)
{
    mNodeType = _T("Register");
    mNodeReg = dynamic_cast<OcGenIRegister*>(mNode);
}

GenICamRegisterItem::~GenICamRegisterItem()
{
}

void GenICamRegisterItem::Draw(CDC * dc, CRect &rect)
{
    GenICamItem::Draw(dc, rect);
    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);
}

bool GenICamRegisterItem::IsDataInvalid(bool ImposeFlg)
{
    return false;
}

bool GenICamRegisterItem::RefreshItem(CDC * dc, bool ImposeFlg)
{
    return false;
}

void GenICamRegisterItem::Polling(CDC * BmpDC, CDC * DisplayDC, CRect & DisplayRect)
{
}

void GenICamRegisterItem::Description(ToolTipParam & ToolTip)
{
    DescriptionTitle(ToolTip);

    CString Temp;
    Temp.Format(_T("Length: %d Bytes\r\n\r\n"), mNodeReg->GetLength());
    ToolTip.Description += Temp;

    DescriptionFeature(ToolTip);
}

GenICamEnumItem::GenICamEnumItem(OcGenINode * Node, ItemParam & Param)
    : GenICamItem(Node, Param)
{
    mEnumReg = dynamic_cast<OcGenIEnumeration*>(mNode);
    mNodeType = _T("Enumeration");
}

GenICamEnumItem::~GenICamEnumItem()
{
}

bool GenICamEnumItem::Create()
{
    CComboBox* Box = new CComboBox;
    Box->Create(WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST, CRect(0, 0, 100, 100), mParentWnd, mID);
    mMFCItemList.push_back(Box);
    //CheckAndRefreshAllEntry();
    return GenICamItem::Create();
}

void GenICamEnumItem::Draw(CDC * dc, CRect &rect)
{
    GenICamItem::Draw(dc, rect);
    CRect DisRect = rect;
    DisRect.left += rect.Width() / 2;
    dc->Rectangle(DisRect);
    if (mNode->IsReadable())
    {
        OcGenIEnumEntry * SelEntry = mEnumReg->GetCurSelEntry();

        if (!SelEntry || SelEntry->GetDisplayName().IsEmpty())
            dc->DrawText(mValueHeaderSpace + mCurValueString.GetWchar(), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);
        else
            dc->DrawText(mValueHeaderSpace + SelEntry->GetDisplayName().GetWchar(), DisRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_WORDBREAK);

        if (IsCreate())
            dynamic_cast<CComboBox*>(mMFCItemList[0])->SetCurSel(FindData(mCurValueString));
    }

}

bool GenICamEnumItem::RefreshItem(CDC* dc, bool ImposeFlg)
{
    if (!RefreshCheck(ImposeFlg))
        return false;

    if (dc)
        Draw(dc, mItemRect);

    if (IsCreate())
    {
        CheckAndRefreshAllEntry();
        mMFCItemList[0]->EnableWindow(mEnableFlg);
    }

    return true;
}

OcResult GenICamEnumItem::UpData()
{
    if (!IsCreate())
        return OcResult::OK;

    if (!IsEnable())
        return OcResult::OK;

    CComboBox* Box = dynamic_cast<CComboBox*>(mMFCItemList[0]);

    int64_t PcValue = Box->GetItemData(Box->GetCurSel());
    int64_t DeviceValue;
    mEnumReg->GetValue(DeviceValue);
    OcResult Result = OcResult::OK;
    if (PcValue != DeviceValue)
    {
        Result = mEnumReg->SetValue(PcValue);
        if (Result.IsOK())
            mValueChange = true;
    }

    return Result;
}

void GenICamEnumItem::Description(ToolTipParam & ToolTip)
{
    DescriptionTitle(ToolTip);
    DescriptionFeature(ToolTip);

    OcGenINodeList EntryList;
    mEnumReg->GetEntryList(EntryList);
    OcGenIEnumEntry* Entry;
    CString Temp;
    OcString EntryName;
    int64_t EntryValue;

    for (size_t i = 0; i < EntryList.GetSize(); i++)
    {
        Entry = dynamic_cast<OcGenIEnumEntry*>(EntryList[i]);
        if (!Entry->IsAvailable())
            continue;
        
        Entry->GetValue(EntryName);
        Entry->GetValue(EntryValue);

        ToolTip.Detailed += _T("\r\n------------------\r\n");

        Temp.Format(_T("%s\r\n"), EntryName.GetWchar());
        ToolTip.Detailed += Temp;
        if (Entry->GetDescription() != "")
        {
            Temp.Format(_T("%s\r\n"), Entry->GetDescription().GetWchar());
            ToolTip.Detailed += Temp;
        }
        ToolTip.Detailed += _T("\r\n");

        Temp.Format(_T("Entry Name: %s\r\n"), EntryName.GetWchar());
        ToolTip.Detailed += Temp;

        Temp.Format(_T("Entry Value: %d  (Hex: 0x%08X)\r\n"), EntryValue, EntryValue);
        ToolTip.Detailed += Temp;

        ToolTip.Detailed += _T("Name Space: ");
        OcGenINode::OcNameSpace NameSpace = Entry->GetNameSpace();
        if (OcGenINode::Standard == NameSpace)
            ToolTip.Detailed += _T("Standard\r\n");
        else if (OcGenINode::Custom == NameSpace)
            ToolTip.Detailed += _T("Custom\r\n");
        else
            ToolTip.Detailed += _T("Unknown Name Space\r\n");

        ToolTip.Detailed += _T("Visibility: ");
        OcGenINode::OcVisibility Visibility = Entry->GetVisibility();
        if (OcGenINode::Beginner == Visibility)
            ToolTip.Detailed += _T("Beginner\r\n");
        else if (OcGenINode::Expert == Visibility)
            ToolTip.Detailed += _T("Expert\r\n");
        else if (OcGenINode::Guru == Visibility)
            ToolTip.Detailed += _T("Guru\r\n");
        else if (OcGenINode::Invisible == Visibility)
            ToolTip.Detailed += _T("Invisible\r\n");
        else
            ToolTip.Detailed += _T("Undefined Visibility\r\n");

    }

}

void GenICamEnumItem::CheckAndRefreshAllEntry(void)
{
    OcGenINodeList EntryList;
    mEnumReg->GetEntryList(EntryList);
    int64_t DeviceValue;
    mEnumReg->GetValue(DeviceValue);

    CComboBox* Box = dynamic_cast<CComboBox*>(mMFCItemList[0]);

    Box->ResetContent();
    OcGenIEnumEntry* Entry;
    OcString EntryName;
    int64_t EntryValue;
    int Index = 0;
    int SelID = -1;

    for (int i = 0; i < (int)EntryList.GetSize(); i++)
    {
        Entry = dynamic_cast<OcGenIEnumEntry*>(EntryList[i]);
        if (!Entry->IsAvailable())
            continue;
        EntryName = Entry->GetDisplayName();
        if (EntryName.IsEmpty())
            Entry->GetValue(EntryName);
        Entry->GetValue(EntryValue);
        Box->InsertString(Index, EntryName.GetWchar());
        Box->SetItemData(Index, (DWORD_PTR)EntryValue);
        if (EntryValue == DeviceValue)
            SelID = Index;
        Index++;
    }

    Box->SetCurSel(SelID);
}

int GenICamEnumItem::FindData(OcString EntryValue)
{
    CComboBox* Box = dynamic_cast<CComboBox*>(mMFCItemList[0]);
    int Index = 0;
    OcGenINodeList EntryList;
    mEnumReg->GetEntryList(EntryList);
    
    OcGenIEnumEntry* Entry;

    OcString EntryName;
    for (int i = 0; i < (int)EntryList.GetSize(); i++)
    {
        Entry = dynamic_cast<OcGenIEnumEntry*>(EntryList[i]);
        if (!Entry->IsAvailable())
            continue;
        Entry->GetValue(EntryName);
        if (EntryName == EntryValue)
            return Index;
        Index++;
    }
    return -1;
}

MFCItem::MFCItem()
{
    mShowFlg = false;
    mCurValueString = "";
    std::vector<CWnd*>().swap(mMFCItemList);
}

MFCItem::~MFCItem()
{
    Destroy();
}

void MFCItem::Destroy()
{
    for (size_t i = 0; i < mMFCItemList.size(); i++)
    {
        mMFCItemList[i]->DestroyWindow();
        delete mMFCItemList[i];
    }
    std::vector<CWnd*>().swap(mMFCItemList);
}

bool MFCItem::ShowWindow(bool Enable)
{
    mShowFlg = Enable;
    for (size_t i = 0; i < mMFCItemList.size(); i++)
    {
        mMFCItemList[i]->ShowWindow(Enable);
        mMFCItemList[i]->RedrawWindow();
    }
    return true;
}

bool MFCItem::IsShow()
{
    return mShowFlg;
}

void MFCItem::MoveWindow(CRect & rect, LONG HeightOffset)
{
    if (!IsCreate())
        return;

    CRect ItemRect = rect;
    ItemRect.left += rect.Width() / 2;
    ItemRect.top -= HeightOffset;
    ItemRect.bottom -= HeightOffset;

    CRect CurRect;
    mMFCItemList[0]->MoveWindow(ItemRect);
}

bool MFCItem::IsCreate() const
{
    return 0 != mMFCItemList.size();
}

