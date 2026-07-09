#pragma once

#include "OcGenINode.h"

namespace OcGenInternalApi
{
    class GenINodeManager;
    class GenINode;
}

class OC_GENICAMLIB_API OcGenIFloat : public OcGenINode
{
public:
    OcResult SetValue(double dValue) const;
    OcResult GetValue(double &dValue) const;
    double GetMin() const;
    double GetMax() const;
    double GetInc() const;
    OcString GetUnit() const;
    OcResult GetRepresentation(OcRepresentation &eRepresentation) const;

private:
    friend class OcGenInternalApi::GenINodeManager;
    OcGenIFloat(OcGenInternalApi::GenINode &INode);
    virtual ~OcGenIFloat();
};
