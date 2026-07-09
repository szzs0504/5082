#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIEnumEntry : public OcGenINode
{
public:
    OcResult GetValue(int64_t &iValue) const;
    OcResult GetValue(OcString &SValue) const;
    OcGenINode* GetEnum();

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIEnumEntry(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIEnumEntry();
};
