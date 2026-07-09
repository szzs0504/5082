#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIString : public OcGenINode
{
public:
    OcResult SetValue(const OcString &SStr) const;
    OcResult GetValue(OcString &SStr) const;
    int64_t GetMaxLength() const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIString(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIString();
};
