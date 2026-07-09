#pragma once

#include "OcGenINode.h"


namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIBoolean : public OcGenINode
{
public:
    OcResult SetValue(bool bValue) const;
    OcResult GetValue(bool &bValue) const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIBoolean(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIBoolean();
};
