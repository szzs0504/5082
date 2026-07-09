#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenICategory : public OcGenINode
{
public:

    OcResult GetFeaturesList(OcGenINodeList &SList) const;
    size_t GetFeaturesCnt() const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenICategory(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenICategory();
};