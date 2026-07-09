#pragma once

#ifdef __GNUC__

#define OC_GENICAMLIB_API 

#else

    #ifdef OC_GENICAMLIB_EXPORTS

        #if defined(_AFXDLL)
        #define OC_GENICAMLIB_API __declspec(dllexport)
        #else
        #define OC_GENICAMLIB_API 
        #endif

    #else

        #if defined(_AFXDLL)
        #define OC_GENICAMLIB_API __declspec(dllimport)
        #else
        #define OC_GENICAMLIB_API 
        #endif

        #ifdef _AFXDLL
        #define LOAD_LIB_TITLE "OcDeviceApi"
        #else
        #define LOAD_LIB_TITLE "OcGenICam"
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

        #pragma comment( lib, LOAD_LIB_TITLE LOAD_LIB_TYPE LOAD_SOLUTION_CONFIG_TYPE LOAD_SOLUTION_PLATFORM_TYPE ".lib" )

        #undef LOAD_LIB_TITLE
        #undef LOAD_LIB_TYPE
        #undef LOAD_SOLUTION_CONFIG_TYPE
        #undef LOAD_SOLUTION_PLATFORM_TYPE

    #endif

#endif

#include "OcTypesLib.h"
#include "OcString.h"
#include "OcResult.h"

#include "GenApi/GenApi.h"
using namespace std; 
using namespace GenICam;
using namespace GenApi;
