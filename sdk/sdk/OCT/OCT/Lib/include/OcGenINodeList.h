#pragma once

#include "OcGenICamLib.h"

namespace OcGenInternalApi
{
    class GenINodeList;
}

class OcGenINode;

class OC_GENICAMLIB_API OcGenINodeList
{
public:
    OcGenINodeList();
    virtual ~OcGenINodeList();

    size_t GetSize() const;
    OcGenINode *operator[](size_t iIndex);

private:
    friend class OcGenINode;
    OcGenInternalApi::GenINodeList *mINodeList;
};

