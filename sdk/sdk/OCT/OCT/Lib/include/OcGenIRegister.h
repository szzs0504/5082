#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIRegister : public OcGenINode
{
public:
    OcResult Set(const uint8_t* uBuffer, int64_t iSize) const;
    OcResult Get(uint8_t* uBuffer, int64_t iSize) const;
    int64_t GetLength() const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIRegister(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIRegister();
};
