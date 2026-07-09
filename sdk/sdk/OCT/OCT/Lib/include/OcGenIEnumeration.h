#pragma once

#include "OcGenINode.h"
#include "OcGenIEnumEntry.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIEnumeration : public OcGenINode
{
public:

    OcResult SetValue(int64_t iValue) const;
    OcResult GetValue(int64_t &iValue) const;
    OcResult SetValue(const OcString &SValue) const;
    OcResult GetValue(OcString &SValue) const;

    size_t GetEntryCount() const;
    OcGenIEnumEntry* GetEntry(size_t iIndex) const;
    OcGenIEnumEntry* GetEntry(const OcString &SName) const;
    OcGenIEnumEntry* GetCurSelEntry() const;

    OcResult GetEntryList(OcGenINodeList &SList) const;


private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIEnumeration(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIEnumeration();
};
