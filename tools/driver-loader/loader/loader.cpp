#include "loader.h"
#include <stdio.h>
#include <wchar.h>
#include <wintrust.h>
#include <softpub.h>
#pragma comment(lib, "wintrust.lib")
// ------------------------------------------------------------
// Implementation skeleton. Fill in the TODOs.
// Every function must return 0 on success, or the raw Win32 error
// from GetLastError() on failure. Do NOT swallow errors.
// ------------------------------------------------------------

DWORD LoadDriver(LPCWSTR sysPath, LPCWSTR serviceName, LPCWSTR displayName)
{
    // 1. OpenSCManagerW(NULL, NULL, SC_MANAGER_CREATE_SERVICE | SC_MANAGER_CONNECT)
    // 2. OpenServiceW(svcName, SERVICE_START | SERVICE_QUERY_STATUS)
    //    - if ERROR_SERVICE_DOES_NOT_EXIST:
    //        CreateServiceW(..., sysPath, SERVICE_KERNEL_DRIVER,
    //                       SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL, ...)
    // 3. StartServiceW(hSvc, 0, NULL)
    //    - if ERROR_SERVICE_ALREADY_RUNNING: treat as success
    // 4. CloseServiceHandle on both handles on every path

    SC_HANDLE hscm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CREATE_SERVICE | SC_MANAGER_CONNECT);
    if (!hscm)
    {
        DWORD err = GetLastError();
        //CloseServiceHandle(hSCM);
        wprintf(L"打开ScM管理器失败,err码=%lu\n", err);
        return err;
    }

    SC_HANDLE hSvc = OpenServiceW(hscm, serviceName, SERVICE_START | SERVICE_QUERY_STATUS);
    if (!hSvc)
    {
        DWORD err = GetLastError();
        if (err == ERROR_SERVICE_DOES_NOT_EXIST)//1060错误代表内有创建
        {
            hSvc = CreateServiceW(hscm, serviceName, displayName, SERVICE_ALL_ACCESS,
                SERVICE_KERNEL_DRIVER, SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL, sysPath,
                NULL, NULL, NULL, NULL, NULL);
            
            if (!hSvc)
            {
                DWORD err = GetLastError();
                wprintf(L"创建失败err=%lu\n",err);
                CloseServiceHandle(hscm);
                return err;
            }
        }
        else
        {
            CloseServiceHandle(hscm);
            wprintf(L"服务打开失败%lu\n", err);
            return err;
        }
    }
    else
    {
        
        wprintf(L"服务已经打开\n");
    }

    BOOL ji = StartServiceW(hSvc, 0, NULL);
    if (!ji)
    {
        DWORD err = GetLastError();
        if (err== ERROR_SERVICE_ALREADY_RUNNING)
        {
            wprintf(L"服务已经在跑\n");
        }
        else
        {
            wprintf(L"err=%lu\n",err);
            CloseServiceHandle(hSvc);
            CloseServiceHandle(hscm);
            return err;
        }
    }
    else
    {
        wprintf(L"启动成功\n");
    }



    /*SC_HANDLE hSvc = OpenServiceW(hscm, serviceName, SERVICE_START | SERVICE_QUERY_STATUS);
    if (!hSvc)
    {
        DWORD err = GetLastError();
        if (err== ERROR_SERVICE_DOES_NOT_EXIST)
        {
            SC_HANDLE h_cs = CreateServiceW(hscm, serviceName, displayName, SERVICE_ALL_ACCESS,
                SERVICE_KERNEL_DRIVER, SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL, sysPath,
                NULL, NULL, NULL, NULL, NULL);

            if (!h_cs)
            {
                CloseServiceHandle(hSvc);
                CloseServiceHandle(hscm);
            }
            BOOL ji = StartServiceW(h_cs, 0, NULL);
            if (!ji)
            {
                DWORD err = GetLastError();
                if (err= ERROR_SERVICE_ALREADY_RUNNING)
                {
                    printf("已经在跑了");
                }
                else
                {
                    printf("启动失败");
                }
            }
            else
            {
                printf("启动成功");
            }
        }
        else
        {
            CloseServiceHandle(hscm);
            wprintf(L"打开服务失败,err码=%lu", hSvc);
            return (DWORD)hSvc;
        }
    }*/

    CloseServiceHandle(hSvc);
    CloseServiceHandle(hscm);

    return 0;
}

DWORD StopDriver(LPCWSTR serviceName)
{
    SC_HANDLE hscm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!hscm)
    {
        DWORD err = GetLastError();
        //CloseServiceHandle(hscm);
        wprintf(L"打开ScM管理器失败,err码=%lu\n", err);
        return err;
    }

    SC_HANDLE hSvc = OpenServiceW(hscm, serviceName, SERVICE_STOP | SERVICE_QUERY_STATUS);
    if (!hSvc)
    {
        DWORD err1 = GetLastError();
        if (err1== ERROR_SERVICE_DOES_NOT_EXIST)
        {
            wprintf(L"注册名对象并未创键\n");
            CloseServiceHandle(hscm);
            return err1;
        }
        else
        {
            wprintf(L"除了1060外的其他打开注册失误\n");
            CloseServiceHandle(hscm);
            return  err1;
        }
        
    }

    SERVICE_STATUS status = { 0 };
    BOOL jji=ControlService(hSvc, SERVICE_CONTROL_STOP, &status);
    if (!jji)
    {
        DWORD err2 = GetLastError();
        CloseServiceHandle(hSvc);
        CloseServiceHandle(hscm);
        return err2;
    }


    BOOL stopped = FALSE;
    for (int i = 0; i < 50; i++)
    {
        Sleep(200);
        SERVICE_STATUS_PROCESS sp = { 0 };
        DWORD needed = 0;
        bool jio = QueryServiceStatusEx(hSvc, SC_STATUS_PROCESS_INFO, (LPBYTE)&sp, sizeof(sp), &needed);
        if (!jio)
        {
            DWORD err3 = GetLastError();
            CloseServiceHandle(hSvc);
            CloseServiceHandle(hscm);
            return err3;
        }

        if (sp.dwCurrentState== SERVICE_STOPPED)
        {
            stopped = TRUE;
            break;
        }
    }

    if (stopped!=TRUE)
    {
        wprintf(L"暂停失败服务\n");
        CloseServiceHandle(hSvc);
        CloseServiceHandle(hscm);
        return ERROR_TIMEOUT;
    }
    wprintf(L"暂停成功服务\n");
    CloseServiceHandle(hSvc);
    CloseServiceHandle(hscm);
    // 1. OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT)
    // 2. OpenServiceW(serviceName, SERVICE_STOP | SERVICE_QUERY_STATUS)
    // 3. ControlService(hSvc, SERVICE_CONTROL_STOP, &status)
    // 4. CloseServiceHandle
    return 0;
}

DWORD DeleteDriver(LPCWSTR serviceName)
{
    SC_HANDLE hscm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!hscm)
    {
        DWORD err = GetLastError();
        //CloseServiceHandle(hscm);
        wprintf(L"打开ScM管理器失败,err码=%lu\n", err);
        return err;
    }

    SC_HANDLE hSvc = OpenServiceW(hscm, serviceName, DELETE | SERVICE_STOP | SERVICE_QUERY_STATUS);
    if (!hSvc)
    {
        DWORD err1 = GetLastError();
        if (err1 == ERROR_SERVICE_DOES_NOT_EXIST)
        {
            wprintf(L"注册名对象并未创键\n");
            CloseServiceHandle(hscm);
            return err1;
        }
        else
        {
            wprintf(L"除了1060外的其他打开注册失误\n");
            CloseServiceHandle(hscm);
            return  err1;
        }

    }

    SERVICE_STATUS status = { 0 };
    BOOL jji = ControlService(hSvc, SERVICE_CONTROL_STOP, &status);
    if (!DeleteService(hSvc))
    {
        DWORD err3 = GetLastError();
        CloseServiceHandle(hSvc);
        CloseServiceHandle(hscm);
        return err3;
    }
    CloseServiceHandle(hSvc);
    CloseServiceHandle(hscm);
    // 1. OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT)
    // 2. OpenServiceW(serviceName, DELETE | SERVICE_STOP | SERVICE_QUERY_STATUS)
    // 3. Try ControlService(STOP); ignore ERROR_SERVICE_NOT_ACTIVE
    // 4. DeleteService(hSvc)
    // 5. CloseServiceHandle
    return 0;
}

DWORD QueryDriver(LPCWSTR serviceName, PDRIVER_INFO info)
{
    if (!serviceName || !info) return ERROR_INVALID_PARAMETER;
    ZeroMemory(info, sizeof(*info));

    BOOL status;

    SC_HANDLE hSCM = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!hSCM)
    {
        DWORD err = GetLastError();
        //CloseServiceHandle(hSCM);
        wprintf(L"打开ScM管理器失败,err码=%lu\n", err);
        return err;
    }

    SC_HANDLE hSvc = OpenServiceW(hSCM, serviceName, SERVICE_QUERY_STATUS | SERVICE_QUERY_CONFIG);
    if (!hSvc)
    {
        DWORD err = GetLastError();
        //CloseServiceHandle(hSvc);
        CloseServiceHandle(hSCM);
        wprintf(L"打开服务失败,err码=%lu\n", err);
        return err;
    }

    SERVICE_STATUS_PROCESS buf = { 0 };
    DWORD needed = 0;
    status = QueryServiceStatusEx(hSvc, SC_STATUS_PROCESS_INFO, (LPBYTE)&buf, sizeof(buf), &needed);
    if (!status)
    {
        DWORD err = GetLastError();
        
        CloseServiceHandle(hSvc);
        CloseServiceHandle(hSCM);
        wprintf(L"查询失败,err码=%lu\n", err);
        return err;
    }
    //    -> info->CurrentState / info->IsRunning
    status = QueryServiceConfigW(hSvc, NULL, 0, (LPDWORD)&needed);
    LPQUERY_SERVICE_CONFIGW bufZ = (LPQUERY_SERVICE_CONFIGW)malloc(needed);
    if (!status)
    {
        
        if (!bufZ)
        {
            CloseServiceHandle(hSvc);
            CloseServiceHandle(hSCM);
            wprintf(L"LPQUERY_SERVICE_CONFIGW/内存开辟失败\n");
        }
        if (!QueryServiceConfigW(hSvc, bufZ, needed, &needed))
        {
            CloseServiceHandle(hSvc);
            CloseServiceHandle(hSCM);
            wprintf(L"QueryServiceConfigW/查询配置失败\n");
        }
    }
    //    -> expect ERROR_INSUFFICIENT_BUFFER (122), allocate 'needed' bytes, call again
    //    -> fill ImagePath / DisplayName / Type / StartType
    // 5. Store serviceName into info->ServiceName (wcsncpy_s)
    // 6. CloseServiceHandle on every path
    wcsncpy_s(info->ServiceName, serviceName, _TRUNCATE);
    
    if (bufZ->lpDisplayName)
    {
        wcsncpy_s(info->DisplayName, bufZ->lpDisplayName, _TRUNCATE);
    }
    if (bufZ->lpBinaryPathName)
    {
        wcsncpy_s(info->ImagePath, bufZ->lpBinaryPathName, _TRUNCATE);
    }
    info->Type = bufZ->dwServiceType;
    info->StartType = bufZ->dwStartType;
    info->CurrentState = buf.dwCurrentState;
    info->IsRunning= (buf.dwCurrentState == SERVICE_RUNNING) ? TRUE : FALSE;

    CloseServiceHandle(hSvc);
    CloseServiceHandle(hSCM);
    return 0;
}

DWORD VerifySignature(LPCWSTR filePath, LPBOOL isSigned)
{
    if (!filePath || !isSigned) return ERROR_INVALID_PARAMETER;
    *isSigned = FALSE;

    DWORD sttr= GetFileAttributesW(filePath);
    if (sttr==INVALID_FILE_ATTRIBUTES)
    {
        return GetLastError();
    }

    WINTRUST_FILE_INFO fi = { 0 };
    fi.cbStruct = sizeof(fi);
    fi.pcwszFilePath = filePath;

    WINTRUST_DATA wd = { 0 };
    wd.cbStruct = sizeof(wd);
    wd.dwUIChoice = WTD_UI_NONE;
    wd.fdwRevocationChecks = WTD_REVOKE_NONE;
    wd.dwUnionChoice = WTD_CHOICE_FILE;
    wd.pFile = &fi;
    wd.dwStateAction = WTD_STATEACTION_VERIFY;

    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    LONG lr = WinVerifyTrust(NULL, (GUID*)&action, &wd);
    wd.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(NULL, (GUID*)&action, &wd);
    *isSigned = (lr == 0) ? TRUE : FALSE;
    if (lr == 0) return 0;
    return (DWORD)lr;
    // Minimal version first:
    //   WINTRUST_FILE_INFO + WINTRUST_DATA + GUID action WINTRUST_ACTION_GENERIC_VERIFY_V2
    //   WinVerifyTrust(NULL, &action, &data)
    //   -> set *isSigned from the result
    // Link wintrust.lib.
    
}

DWORD EnumDrivers(PDRIVER_INFO infos, LPDWORD count)
{
    if (!count) return ERROR_INVALID_PARAMETER;
    // 1. OpenSCManagerW(NULL, NULL, SC_MANAGER_ENUMERATE_SERVICE)
    // 2. EnumServicesStatusExW(hSCM, SC_ENUM_PROCESS_INFO,
    //                          SERVICE_DRIVER, SERVICE_STATE_ALL,
    //                          NULL, 0, &needed, &returned, NULL, NULL)
    //    -> expect ERROR_MORE_DATA (234), allocate, call again
    // 3. If infos == NULL: just return the number in *count
    //    Else: for each entry, copy ServiceName / DisplayName, and
    //          optionally QueryDriver() to enrich ImagePath/StartType
    // 4. CloseServiceHandle

    SC_HANDLE hScm = OpenSCManager(NULL, NULL, SC_MANAGER_ENUMERATE_SERVICE);
    if (!hScm)
    {
        DWORD err= GetLastError();
        wprintf(L"打开scm失败=%p\n", hScm);
        return err;
    }

    DWORD needed = 0;
    DWORD returned = 0;
    char* Infobuf = NULL;
    BOOL EnumS = EnumServicesStatusEx(hScm, SC_ENUM_PROCESS_INFO, SERVICE_DRIVER, SERVICE_STATE_ALL,
        NULL, 0, &needed, &returned, 0, NULL);

   
    if (!EnumS)
    {
        DWORD err = GetLastError();
        //wprintf(L"错误码1=%lu,needed=%lu,returned=%lu\n", err, needed, returned);
        if (err == ERROR_MORE_DATA)
        {
            
            Infobuf = (char*)malloc(needed);
            if (!Infobuf)
            {
                wprintf(L"内存开辟失败\n");
                CloseServiceHandle(hScm);
                return ERROR_NOT_ENOUGH_MEMORY;
            }
            
            EnumS = EnumServicesStatusEx(hScm, SC_ENUM_PROCESS_INFO, SERVICE_DRIVER, SERVICE_STATE_ALL,
                (LPBYTE)Infobuf, needed, &needed, &returned, 0, NULL);
            DWORD err2 = GetLastError();
            if (EnumS)
            {
                if (infos == NULL)
                {
                    *count = returned;
                    free(Infobuf);
                    CloseServiceHandle(hScm);
                    return 0;
                }
                
                DWORD capacity = *count;          // 先读容量
                DWORD n = min(returned, capacity);
                
                ENUM_SERVICE_STATUS_PROCESSW* Serinfo = (ENUM_SERVICE_STATUS_PROCESSW*)Infobuf;
                for (DWORD i = 0; i < n; i++)
                {
                    memset(&infos[i], 0, sizeof(DRIVER_INFO));
                    wcsncpy_s(infos[i].ServiceName, 256, Serinfo[i].lpServiceName,_TRUNCATE);
                    wcsncpy_s(infos[i].DisplayName, 512, Serinfo[i].lpDisplayName, _TRUNCATE);
                    //数组和指针无法把内容连续铺开并赋值，这里只能用copy，成块地挪进去。


                    infos[i].Type = Serinfo[i].ServiceStatusProcess.dwServiceType;
                    infos[i].CurrentState = Serinfo[i].ServiceStatusProcess.dwCurrentState;
                    infos[i].IsRunning= (Serinfo[i].ServiceStatusProcess.dwCurrentState == SERVICE_RUNNING);
                    infos[i].StartType = 0xFFFFFFFF;

                   // if (i < 10)
                        //wprintf(L"%lu %-32ls %-48ls state=%lu\n", i, infos[i].ServiceName, infos[i].DisplayName, infos[i].CurrentState);
                   
                }
                *count = n;
                if (returned > capacity)
                {
                    *count = returned;         // 不够:告诉调用方总共需要多少
                    free(Infobuf);
                    CloseServiceHandle(hScm);
                    return ERROR_INSUFFICIENT_BUFFER;   // 122
                }
            }
            else
            {
                wprintf(L"第二次调用失败=err%lu\n",err2);
                free(Infobuf);
                CloseServiceHandle(hScm);
                return err2;
            }
        }
        else
        {
            wprintf(L"枚举错误码=%lu\n", err);
            CloseServiceHandle(hScm);
            return err;
        }
    }
    else
    {
        // 空手调用竟然成功 = 系统里没有驱动服务
        *count = returned;
        CloseServiceHandle(hScm);
        return 0;
    }
    

    free(Infobuf);
    CloseServiceHandle(hScm);
    
    return 0;
}

LPCWSTR LoaderErrorText(DWORD errorCode)
{
    switch (errorCode)
    {
    case 0:    return L"成功";
    case 5:    return L"拒绝访问(权限不足,需管理员)";
    case 577:  return L"签名验证失败(ERROR_VERIFY_REQUIRED)";
    case 52:   return L"驱动签名验证失败(设备管理器 Code 52)";
    case 1275: return L"驱动被策略阻止(ERROR_DRIVER_BLOCKED)";
    case 1058: return L"服务已禁用(Start=4)";
    case 1060: return L"服务不存在";
    case 1073: return L"服务已存在";
    case 193:  return L"映像格式不对(位数不匹配)";
    case 31:   return L"通用失败(可能是 DriverEntry 返回失败)";
    case 2:    return L"文件不存在";
    case 120:  return L"未实现";
    case 1051: return L"有依赖服务,先停依赖";
    case 1052: return L"PnP 驱动不接受 SCM 控制,用 devcon disable/enable";
    case 1062: return L"服务未运行";
    case 1072: return L"已标记删除,重启后生效";
    case 1460: return L"等待超时";
    default:   break;
    }

    static WCHAR buf[512];
    DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, errorCode, 0, buf, 512, NULL);
    if (n == 0)
        swprintf_s(buf, L"未知错误 %lu", errorCode);
    return buf;
}

//LPCWSTR LoaderErrorText(DWORD errorCode)
//{
//    // Lookup table first (hand-written, interview-ready):
//    //   5 ERROR_ACCESS_DENIED, 577 ERROR_VERIFY_REQUIRED, 52 CM_PROB_FAILED_DRIVER,
//    //   1275 ERROR_DRIVER_BLOCKED, 1058 ERROR_SERVICE_DISABLED,
//    //   1060 ERROR_SERVICE_DOES_NOT_EXIST, 1073 ERROR_SERVICE_EXISTS,
//    //   193 ERROR_BAD_EXE_FORMAT, 31 ERROR_GEN_FAILURE, 2 ERROR_FILE_NOT_FOUND
//    // Fallback: FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,...)
//    // Return a static/thread-local buffer, never a dangling pointer.
//    return L"not implemented";
//}
