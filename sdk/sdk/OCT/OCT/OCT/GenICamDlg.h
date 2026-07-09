#pragma once

#include "GenICamItem.h"

// GenICamDlg 对话框

class GenICamDlg : public CDialog, AttentionBox
{
    DECLARE_DYNAMIC(GenICamDlg)

public:
    GenICamDlg(CWnd* pParent = NULL);   // 标准构造函数
    virtual ~GenICamDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_GENICAM_MENU };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

    DECLARE_MESSAGE_MAP()

public:
    void CreateMenuMap(OcGenINode * Root);
    void SetGenICamPollingEnable(bool Enable);

protected:
    void SetConnectLostFlg(bool Lost);

private:
    void IniParam();
    void CalcItemOnSize();
    void DrawBackGround();
    void CreateItemBitMap();
    void ItemBitMapPaint(bool DrawSelItem = true);
    void ItemPollingPaint();
    void ShowSelItemDlg();
    void CreateItemTree(GenICamItem** RootItem, OcGenINode* Node, intptr_t LayerNum);
    void RefreshItemMap();
    void RefreshPollingItem();
    void CreateItemMap(GenICamItem* Item);
    void DrawItemMap(CDC *dc = NULL);
    void RefreshItmeParam(CDC* dc, bool ImposeFlg);
    void SetSelectID(LONG NewID);
    void RefreshScroll();
    void GenICamUpData();
    void RefreshToolTip(CPoint & pt);
    void RefreshDescriptiongEdit();
    bool MouseWheel(MSG * pMsg);

private:
    CWnd * mParentWnd;
    CStatic mItemMenuMap;
    CScrollBar mMapScrollBar;
    CEdit mDescriptionEdit;
    CBrush mUnSelectBrush;
    CBrush mSelectBrush;
    CPen mItemPen;
    CFont mCategoryFont;
    CFont mItemFont;
    CRect mSelItemRect;
    CBitmap* mItemBitMap;
    bool mIsToopTipShow;
    CToolTipCtrl mToolTip;
    GenICamItem::ToolTipParam mToolTipParam;
    bool OnInitFinish;

private:
    LONG mFontHeight;
    LONG mMapItemHeight;
    LONG mMapItemWidth;
    LONG mShowStartIndex;
    LONG mMapItemNum;
    LONG mCurSelID;
    OcGenINode::OcVisibility mVisibility;

    GenICamItem* mRootItem;
    std::vector<GenICamItem*>mItemMapList;

    typedef struct
    {
        GenICamItem* Item;
        uint32_t ItemID;
        OcString ItemName;
    }GenICamPollingItem;
    std::vector<GenICamPollingItem>mPollingItemList;

private:
    static DWORD WINAPI GenICamPollingThreadHandle(LPVOID lpParam);
    HANDLE mHandle;
    bool mStartThread;
    bool mGenICamPollingEnable;
    bool mConnectLost;


public:
    virtual BOOL OnInitDialog();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
    afx_msg LRESULT OnUserrefreshstate(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnGenipollingrefresh(WPARAM wParam, LPARAM lParam);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnButtonClick();
    afx_msg void OnEnSetfocusEditGenicamDescription();
    afx_msg void OnDestroy();
};
