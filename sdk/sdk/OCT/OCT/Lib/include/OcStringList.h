#pragma once

#include "OcString.h"

namespace OcTypeInternalApi
{
    class StringList;
}


class OC_TYPESLIB_API OcStringList
{
public:
    OcStringList();
    virtual ~OcStringList();

    size_t GetSize() const;
    OcString operator[](size_t iIndex);

private:
    friend class OcTypeManager;
    OcTypeInternalApi::StringList* mStringList;
};
