#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenICommand : public OcGenINode
{
public:
    OcResult Execute() const;
    OcResult IsDone(bool &bDone) const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenICommand(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenICommand();
};
