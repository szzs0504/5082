#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIInteger : public OcGenINode
{
public:
    OcResult SetValue(int64_t iValue) const;
    OcResult GetValue(int64_t &iValue) const;
    int64_t GetMin() const;
    int64_t GetMax() const;
    int64_t GetInc() const;
    OcResult GetRepresentation(OcRepresentation &eRepresentation) const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIInteger(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIInteger();
};
