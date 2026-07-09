#pragma once

#ifdef __GNUC__

#define OC_DRIVERLIB_API 

#else

    #ifdef OC_DRIVERLIB_EXPORTS

        #if defined(_AFXDLL)
        #define OC_DRIVERLIB_API __declspec(dllexport)
        #else
        #define OC_DRIVERLIB_API 
        #endif

    #else

        #if defined(_AFXDLL)
        #define OC_DRIVERLIB_API __declspec(dllimport)
        #else
        #define OC_DRIVERLIB_API 
        #endif

        #ifdef _AFXDLL
        #define LOAD_LIB_TYPE "_library"
        #else
        #define LOAD_LIB_TYPE "_staticlibrary"
        #endif

        #ifdef _DEBUG
        #define LOAD_SOLUTION_CONFIG_TYPE "_Debug"
        #else
        #define LOAD_SOLUTION_CONFIG_TYPE "_Release"
        #endif

        #ifdef _WIN64
        #define LOAD_SOLUTION_PLATFORM_TYPE "_x64"
        #else
        #define LOAD_SOLUTION_PLATFORM_TYPE "_x86"
        #endif

        #pragma comment( lib, "OcDriver" LOAD_LIB_TYPE LOAD_SOLUTION_CONFIG_TYPE LOAD_SOLUTION_PLATFORM_TYPE ".lib" )

        #undef LOAD_LIB_TYPE
        #undef LOAD_SOLUTION_CONFIG_TYPE
        #undef LOAD_SOLUTION_PLATFORM_TYPE

    #endif

#endif

#include "OcTypesLib.h"
#include "OcString.h"
#include "OcResult.h"


