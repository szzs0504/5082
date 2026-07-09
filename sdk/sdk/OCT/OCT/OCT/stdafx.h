
// stdafx.h : 标准系统包含文件的包含文件，
// 或是经常使用但不常更改的
// 特定于项目的包含文件

#pragma once

#ifndef VC_EXTRALEAN
#define VC_EXTRALEAN            // 从 Windows 头中排除极少使用的资料
#endif

#include "targetver.h"

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS      // 某些 CString 构造函数将是显式的

// 关闭 MFC 对某些常见但经常可放心忽略的警告消息的隐藏
#define _AFX_ALL_WARNINGS

#ifdef _DEBUG
//#include <vld.h>
#endif

#include <afxwin.h>         // MFC 核心组件和标准组件
#include <afxext.h>         // MFC 扩展


#include <afxdisp.h>        // MFC 自动化类



#ifndef _AFX_NO_OLE_SUPPORT
#include <afxdtctl.h>           // MFC 对 Internet Explorer 4 公共控件的支持
#endif
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>             // MFC 对 Windows 公共控件的支持
#endif // _AFX_NO_AFXCMN_SUPPORT

#include <afxcontrolbars.h>     // 功能区和控件条的 MFC 支持

#include <conio.h>








#ifdef _UNICODE
#if defined _M_IX86
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_X64
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#else
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif
#endif


#define APSTUDIO_INVOKED


#define SAFE_DELETE(p) if(p){delete p; p=NULL;}
#define SAFE_DELETE_FUNC(p, func) if(p){func; p=NULL;}




//消息定义
#define WM_USERREFRESHSTATE (WM_USER+1000) //状态刷新
#define WM_DEVICEPICTUREREFRESH (WM_USER+1001) //设备图像刷新
#define WM_DEVICECONNECTLOST (WM_USER+1002) //连接中断
#define WM_DEVICESTREAMLOST (WM_USER+1003) //视频流中断
#define WM_DEVICEDISCOVERY (WM_USER+1004) //发现新设备
#define WM_DEVICEDISCONNECT (WM_USER+1005) //关闭连接
#define WM_GIGEDEVICEFORCEIP (WM_USER+1006) //Gige设备修改IP
#define WM_DEBUGMSGREFRESH (WM_USER+1007) //Debug界面信息显示控件刷新
#define WM_STREAMMSGREFRESH (WM_USER+1008) //Stream相关信息刷新
#define WM_GENIPOLLINGREFRESH (WM_USER+1009) //GenICam Polling属性刷新
#define WM_DEVICELISTREFRESH (WM_USER+1010) //设备树强制刷新
#define WM_CAPTURESTOP (WM_USER+1011) //停止捕获
#define WM_CAPTUREERROR (WM_USER+1012) //捕获错误
#define WM_REFRESHDISPLAYAREA (WM_USER+1013) //刷新显示区域
#define WM_ACQUISITIONSTART (WM_USER+1014) //AcquisitionStart
#define WM_ACQUISITIONSTOP (WM_USER+1015) //AcquisitionStop
#define WM_STOPSTREAMMSGREFRESH (WM_USER+1016) //Stop后Stream相关信息刷新


#include "resource.h"
//ID自定义
#define ID_GENICAM_ITEM _APS_NEXT_CONTROL_VALUE

#define ID_RBMENU_USERITEM (_APS_NEXT_COMMAND_VALUE)
#define MAX_RBMENU_ITEMCNT (1000)

#include "AttentionDlg.h"

class OcDeviceInfo;
bool IsSameDevice(OcDeviceInfo * DeviceInfo1, OcDeviceInfo * DeviceInfo2);

#define CAPTURECARD_ENABLE
