#pragma once

#include "OcGenICamLib.h"
#include "OcGenINodeList.h"

namespace OcGenInternalApi
{
    class GenINode;
    class GenINodeManager;
}

class OcGenINodeCallBack;
class OcGenINodeMap;

class OC_GENICAMLIB_API OcGenINode
{
public:

    typedef enum
    {
        NI,NA,WO,RO,RW,
        UndefinedAccesMode,
        CycleDetectAccesMode,
    }OcAccessMode;
    OcAccessMode GetAccessMode() const;

    OcString GetName() const;

    OcGenINodeMap* GetNodeMap() const;

    typedef enum
    {
        Integer,Boolean,Command,Float,String,Register,Category,Enumeration,EnumEntry,
        UnknownType,
    }OcNodeType;
    OcNodeType GetType() const;

    OcString GetCategory() const;
    OcString GetToolTip() const;

    typedef enum
    {
        Beginner, Expert, Guru, Invisible,
        UndefinedVisibility = 99,
    }OcVisibility;
    OcVisibility GetVisibility() const;

    void InvalidateNode();

    OcString GetDescription() const;
    OcString GetDisplayName() const;
    
    typedef enum
    {
        Custom,Standard,
        UnknownNameSpace,
    }OcNameSpace;
    OcNameSpace GetNameSpace() const;

    typedef enum
    {
        NoCache, WriteThrough, WriteAround, UnKnowCachingMode,
    }OcCachingMode;

    OcCachingMode GetCachingMode() const;
    int64_t GetPollingTime() const;

    OcResult GetNodeList(OcGenINodeList &List) const;

    bool IsCachable() const;
    bool IsDeprecated() const;
    bool IsReadable() const;
    bool IsWritable() const;
    bool IsImplemented() const;
    bool IsAvailable() const;
    bool IsStreamable() const;
    bool IsVisible(OcVisibility SVisType) const;

    OcString ToString() const;
    OcResult ToString(OcString & Value) const;
    OcResult FromString(const OcString &SValue) const;

    bool IsSelector() const;

    typedef enum
    {
        Linear, Logarithmic, BooleanCheckbox, PureNumber, HexNumber, IPV4Address, MACAddress,
        UnknownRepresentation
    }OcRepresentation;

    OcResult RegisterCallBack(OcGenINodeCallBack* SCallBack);
    OcResult UnregisterCallBack(OcGenINodeCallBack* SCallBack);

    GenApi::INode* GetGenICamINode(void) const;

protected:
    friend class OcGenInternalApi::GenINodeManager;
    friend class OcGenINodeMap;
    friend class OcGenIEventAdapter;
    OcGenINode(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenINode();
    OcGenInternalApi::GenINode *mINode;
};

class OcDevice;
class OcCaptureCard;

class OcGenINodeCallBack
{
public:
    virtual void OnNodeUpdata(OcDevice *SDevice, OcGenINode* SNode) {}
    virtual void OnNodeUpdata(OcCaptureCard *SCaptureCard, OcGenINode* SNode) {}
};


