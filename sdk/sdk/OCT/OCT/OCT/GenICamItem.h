#pragma once
#include "OcDeviceLib.h"
#include "OcDevice.h"

class MFCItem
{
public:
    virtual ~MFCItem();
    bool ShowWindow(bool Enable);
    bool IsShow();

protected:
    MFCItem();

    virtual bool Create() = 0;
    void Destroy();


    virtual void MoveWindow(CRect &rect, LONG HeightOffset);
    bool IsCreate() const;
    OcString mCurValueString;
    std::vector<CWnd*>mMFCItemList;

    CWnd* mParentWnd;
    UINT mID;

private:
    bool mShowFlg;
};

class GenICamItem : public MFCItem
{
public:
    typedef struct
    {
        CWnd * pDlgWnd;
        CWnd* pParentWnd;
        UINT nID;
        intptr_t LayerNum;
        CBrush* SelectBrush;
        CBrush* UnSelectBrush;
        CFont* Font;
        CPen* Pen;
    }ItemParam;

    GenICamItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamItem();

    static GenICamItem* CreateGenICamItem(OcGenINode *Node, ItemParam &Param);

    OcGenINode* GetnGenINode();
    OcGenINode::OcNodeType GetNodeType();
    intptr_t GetLayerNum();

    void Draw(CDC* dc);
    virtual void MoveWindow(CRect &rect, LONG HeightOffset, bool DlgMove = false);
    virtual void SetFocus(bool);
    virtual bool RefreshItem(CDC* dc, bool ImposeFlg);
    virtual OcResult UpData();
    virtual void Polling(CDC* BmpDC, CDC* DisplayDC, CRect &DisplayRect);
    virtual bool DriverValueChange(bool ClearFlag = true);

    typedef struct
    {
        CString Title;
        CString Description;
        CString Detailed;
    }ToolTipParam;
    virtual void Description(ToolTipParam & ToolTip);

public:
    std::vector<GenICamItem*>mIncudeItemList;
    bool mVisibleFlg;

protected:
    OcGenINode *mNode;
    CRect mItemRect;
    CString mNodeName;
    intptr_t mLayerNum;
    CBrush* mSelectBrush;
    CBrush* mUnSelectBrush;
    CFont* mFont;
    CPen* mPen;
    bool mEnableFlg;
    bool mFocusFlg;
    CString mNodeType;
    bool mValueChange;
    CString mValueHeaderSpace;
    CWnd * mDlgWnd;

protected:
    virtual bool Create();
    bool IsEnable();
    bool RefreshCheck(bool ImposeFlg);
    virtual bool IsDataInvalid(bool ImposeFlg);
    virtual void Draw(CDC* dc, CRect &rect);
    virtual void DescriptionTitle(ToolTipParam & ToolTip);
    virtual void DescriptionFeature(ToolTipParam & ToolTip);

private:
    void DestoryItems(GenICamItem *Item);
};


//Integer
class GenICamIntItem : public GenICamItem
{
public:
    GenICamIntItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamIntItem();

    void SetFocus(bool);
    void Description(ToolTipParam & ToolTip);

private:
    void Draw(CDC* dc, CRect &rect);
    bool Create();

private:
    OcGenIInteger* mIntNode;
};


//Boolean
class GenICamBooleanItem : public GenICamItem
{
public:
    GenICamBooleanItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamBooleanItem();

    OcResult UpData();

private:
    void Draw(CDC* dc, CRect &rect);
    bool IsDataInvalid(bool ImposeFlg);
    bool Create();

private:
    OcGenIBoolean* mBoolReg;
    bool mCurValue;
};


//Command
class GenICamCommandItem : public GenICamItem
{
public:
    GenICamCommandItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamCommandItem();

    OcResult UpData();
    void Polling(CDC* BmpDC, CDC* DisplayDC, CRect &DisplayRect);

private:
    void Draw(CDC* dc, CRect &rect);
    bool Create();
    bool IsDataInvalid(bool ImposeFlg);
};


//Float
class GenICamFloatItem : public GenICamItem
{
public:
    GenICamFloatItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamFloatItem();

    void MoveWindow(CRect &rect, LONG HeightOffset, bool DlgMove = false);
    void SetFocus(bool);
    void Description(ToolTipParam & ToolTip);


private:
    void Draw(CDC* dc, CRect &rect);
    bool Create();
    CString mUnitName;
    LONG mUnitLenght;
    OcGenIFloat *mNodeFloat;
};


//String
class GenICamStringItem : public GenICamItem
{
public:
    GenICamStringItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamStringItem();

    void SetFocus(bool);
    void Description(ToolTipParam & ToolTip);

private:
    void Draw(CDC* dc, CRect &rect);
    bool Create();

private:
    OcGenIString* mNodeString;
};


//Register
class GenICamRegisterItem : public GenICamItem
{
public:
    GenICamRegisterItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamRegisterItem();

    bool RefreshItem(CDC* dc, bool ImposeFlg);
    void Polling(CDC* BmpDC, CDC* DisplayDC, CRect &DisplayRect);
    void Description(ToolTipParam & ToolTip);

private:
    void Draw(CDC* dc, CRect &rect);
    bool IsDataInvalid(bool ImposeFlg);

private:
    OcGenIRegister* mNodeReg;
};


//Category
class GenICamCateItem : public GenICamItem
{
public:
    GenICamCateItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamCateItem();

    bool RefreshItem(CDC* dc, bool ImposeFlg);
    void SetExpand(bool);
    bool IsExpand();
    OcResult UpData();
    void CloseSubItme();
    void Polling(CDC* BmpDC, CDC* DisplayDC, CRect &DisplayRect);

private:
    void CloseCateItme(GenICamCateItem*);
    bool IsDataInvalid(bool ImposeFlg);
    bool mExpandFlg;
};


//Enumeration
class GenICamEnumItem : public GenICamItem
{
public:
    GenICamEnumItem(OcGenINode *Node, ItemParam &Param);
    virtual ~GenICamEnumItem();

    bool RefreshItem(CDC* dc, bool ImposeFlg);
    OcResult UpData();
    void Description(ToolTipParam & ToolTip);

private:
    void Draw(CDC* dc, CRect &rect);
    bool Create();
    void CheckAndRefreshAllEntry(void);
    int FindData(OcString);

private:
    OcGenIEnumeration* mEnumReg;
};
