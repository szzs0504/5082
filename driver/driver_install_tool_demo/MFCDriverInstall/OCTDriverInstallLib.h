#pragma once

// when use dll , open this define
//#define _AFXDLL

#if defined(_AFXDLL)
#define OC_DRV_INSTALL_LIB_API __declspec(dllimport)
#else
#define OC_DRV_INSTALL_LIB_API 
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

#pragma comment( lib, "OCTDriverInstall" LOAD_LIB_TYPE LOAD_SOLUTION_CONFIG_TYPE LOAD_SOLUTION_PLATFORM_TYPE ".lib" )

#undef LOAD_LIB_TYPE
#undef LOAD_SOLUTION_CONFIG_TYPE
#undef LOAD_SOLUTION_PLATFORM_TYPE

//#include <iostream>
//#include <windows.h>

// OCT Driver Install 
class OC_DRV_INSTALL_LIB_API OCTDriverInstall
{
public:
    // return ----0 : installed,  other : not install
    int U3V_GetInstallState();

    // return ----0 : ok,  other : error code
    int U3V_GetDriverVersion(char Version[128]);

    // return ----0 : ok,  other : error code
    int U3V_InstallDriver(char * InfFileName);

    // return ----0 : ok,  other : error code
    int U3V_UnInstallDriver(char * InfFileName);

public:

    // return ----0 : ok,  other : error code
    int GIGE_GetInstallState();

    // return ----0 : ok,  other : error code
    int GIGE_GetDriverVersion(char Version[128]);

    // return ----0 : ok,  other : error code
    int GIGE_InstallDriver(char * InfFileName);

    // return ----0 : ok,  other : error code
    int GIGE_UnInstallDriver();
};


