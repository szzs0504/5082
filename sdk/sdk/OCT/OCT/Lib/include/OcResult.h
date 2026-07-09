#pragma once

#include "OcTypesLib.h"
#include "OcString.h"

class OC_TYPESLIB_API OcResult
{

public:
    typedef enum 
    {
        OK = 0,
        GENICAM_ERROR,
        INVALID_PARAMETER,
        REGISTER_RW_ERROR,
        DRIVER_ERROR,
        DEVICE_ERROR,
        STREAM_ERROR,
        STREAM_TIMEROUT,
        CMDACK_TIMEROUT,
        CONVER_ERROR,
        CAPTURECARD_ERROR,
        FAIL = 0xffff,
    }ERRORCODE;

public:
    OcResult();
    OcResult(ERRORCODE eErrorCode);
    OcResult(ERRORCODE eErrorCode, const OcString &SDescription);
    OcResult(ERRORCODE eErrorCode, const char* str, ...);
    OcResult(const OcResult &SResult);

    ~OcResult();

    OcResult &operator = (const OcResult &SResult);
    bool operator == (const OcResult &SResult) const;
    bool operator != (const OcResult &SResult) const;
    bool operator == (const ERRORCODE &eErrorCode) const;
    bool operator != (const ERRORCODE &eErrorCode) const;

    ERRORCODE GetErrorCode() const;
    OcString GetErrorCodeString() const;
    OcString GetDetailDescription() const;

    bool IsOK() const;
    bool IsFail() const;

private:
    ERRORCODE mErrorCode;
    OcString mDetailDescription;
};