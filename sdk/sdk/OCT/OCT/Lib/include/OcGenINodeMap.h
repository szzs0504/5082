#pragma once

#include "OcGenIInteger.h"
#include "OcGenIBoolean.h"
#include "OcGenICommand.h"
#include "OcGenIFloat.h"
#include "OcGenIString.h"
#include "OcGenIRegister.h"
#include "OcGenICategory.h"
#include "OcGenIEnumeration.h"

namespace OcGenInternalApi
{
    class GenINodeMap;
    class OcGenINodeMapRef;
    class GenINodeManager;
}

class OcGenIEventCallBack;
class OcDevice;
class OcCaptureCard;

class OC_GENICAMLIB_API OcGenINodeMap
{
public:

    OcGenINode* GetRootNode() const;
    OcGenINode* GetNode(const OcString SName) const;

    OcGenIInteger* GetIntegerReg(const OcString SName) const;
    OcGenIBoolean* GetBooleanReg(const OcString SName) const;
    OcGenICommand* GetCommandReg(const OcString SName) const;
    OcGenIFloat* GetFloatReg(const OcString SName) const;
    OcGenIString* GetStringReg(const OcString SName) const;
    OcGenIRegister* GetRegisterReg(const OcString SName) const;
    OcGenICategory* GetCategoryReg(const OcString SName) const;
    OcGenIEnumeration* GetEnumReg(const OcString SName) const;

    OcResult GetIntegerRegValue(const OcString SName, int64_t &iValue) const;
    OcResult SetIntegerRegValue(const OcString SName, int64_t iValue) const;
    OcResult GetBooleanRegValue(const OcString SName, bool &bValue) const;
    OcResult SetBooleanRegValue(const OcString SName, bool bValue) const;
    OcResult CommandExecute(const OcString SName) const;
    OcResult GetFloatRegValue(const OcString SName, double &dValue) const;
    OcResult SetFloatRegValue(const OcString SName, double dValue) const;
    OcResult GetStringRegValue(const OcString SName, OcString &SStr) const;
    OcResult SetStringRegValue(const OcString SName, const OcString &SStr) const;
    OcResult GetEnumRegValue(const OcString SName, OcString &SStr) const;
    OcResult SetEnumRegValue(const OcString SName, const OcString &SStr) const;
    OcResult GetEnumRegValue(const OcString SName, int64_t &iValue) const;
    OcResult SetEnumRegValue(const OcString SName, int64_t iValue) const;

    OcResult InvalidateNodes() const;
    OcResult Poll();

    OcResult RegisterEventCallBack(OcGenIEventCallBack* SCallBack, uint16_t nEventID);
    OcResult UnregisterEventCallBack(OcGenIEventCallBack* SCallBack, uint16_t nEventID = 0);

    OcDevice * GetDevice() const;
    OcCaptureCard * GetCaptureCard() const;

    OcResult GetLastResult();

    GenApi::INodeMap* GetGenICamINodeMap(void) const;

private:
    friend class OcGenInternalApi::OcGenINodeMapRef;
    friend class OcGenIEventAdapter;
    friend class OcGenINode;
    friend class OcGenInternalApi::GenINodeManager;
    GenApi::INodeMap* GetGenICamNodeMap() const;
    OcGenINodeMap(OcGenInternalApi::GenINodeMap &NodeMap);
    virtual ~OcGenINodeMap();
    OcGenInternalApi::GenINodeMap *mINodeMap;
};

class OcGenIEventCallBack
{
public:
    typedef struct
    {
        uint16_t EventId;
        uint16_t StreamChannelId;
        uint64_t BlockId;
        uint64_t Timestamp;
        uint8_t* EventDataBuffer;
        uint32_t BufferSize;
    }EventParam;
    virtual void OnGenICamEvent(OcDevice *SDevice, EventParam Event) {}
    virtual void OnGenICamEvent(OcCaptureCard *SCaptureCard, EventParam Event) {}

};
