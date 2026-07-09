#pragma once

#include "OcTypesLib.h"
#include <string>

class OC_TYPESLIB_API OcString
{
public:
    OcString();
    OcString(const char * cStr);
    OcString(const wchar_t * wcStr);
    OcString(const OcString &SStr);

    ~OcString();

    const OcString &operator = (const OcString &SStr);
    const OcString &operator += (const OcString &SStr);
    OcString operator + (const OcString &SStr) const;
    bool operator == (const char * cStr) const;
    bool operator != (const char * cStr) const;
    bool operator == (const wchar_t * wcStr) const;
    bool operator != (const wchar_t * wcStr) const;
    bool operator == (const OcString & SStr) const;
    bool operator != (const OcString & SStr) const;
    operator const char*() const;
    operator const wchar_t*() const;

    const char* GetChar() const;
    const wchar_t* GetWchar() const;

    void Format(const char* str, ...);

    OcString Split(OcString &Dest, const wchar_t* End) const;
    void Split(std::vector<OcString>&List, const wchar_t* End) const;
    OcString Left(size_t len) const;
    OcString Right(size_t len) const;
    OcString ToLower() const;
    OcString ToUpper() const;

    bool IsEmpty() const;
    size_t GetLength() const;

private:
    std::string *mChar;
    std::wstring *mWchar;
};

