
#include "stdafx.h"

/*
IsWow64Process

确定指定进程是否运行在64位操作系统的32环境（Wow64）下。

64位系统 运行64位程序 返回false

64位系统 运行32位程序 返回true

32位系统 运行64位程序 不能运行

32位系统 运行32程序 返回false


*/

#include <windows.h>  
#include <tchar.h>  

typedef BOOL(WINAPI *LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);

LPFN_ISWOW64PROCESS fnIsWow64Process;

BOOL IsWow64()
{
    BOOL bIsWow64 = FALSE;

    //IsWow64Process is not available on all supported versions of Windows.  
    //Use GetModuleHandle to get a handle to the DLL that contains the function  
    //and GetProcAddress to get a pointer to the function if available.  

    fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(
        GetModuleHandle(TEXT("kernel32")), "IsWow64Process");

    if (NULL != fnIsWow64Process)
    {
        if (!fnIsWow64Process(GetCurrentProcess(), &bIsWow64))
        {
            //handle error  
        }
    }
    return bIsWow64;
}
