#pragma once
#include <windows.h>
#include <stdlib.h>
#include <wchar.h>

// ============================================================
// driver-loader: 驱动加载与审计工具
// 只做正规 SCM 路线:CreateService / StartService / ControlService / DeleteService
// 不做手动映射、不绕 DSE
// ============================================================

// 驱动信息(QueryDriver / EnumDrivers 的输出)
typedef struct _DRIVER_INFO {
    WCHAR ServiceName[256];      // 账本键名
    WCHAR DisplayName[512];      // 显示名
    WCHAR ImagePath[1024];       // 映像路径(可能带 \??\ 前缀)
    DWORD Type;                  // 1 内核驱动 / 2 文件系统驱动
    DWORD StartType;             // 0 boot / 1 system / 2 auto / 3 demand / 4 disabled
    DWORD CurrentState;          // SERVICE_STOPPED / SERVICE_RUNNING ...
    BOOL  IsRunning;             // CurrentState == SERVICE_RUNNING
} DRIVER_INFO, * PDRIVER_INFO;

// 返回一律用 Win32 错误码:0 = 成功;非 0 = 失败(可直接对照错误码表)
// 所有函数失败时必须把错误码原样返回,不允许吞掉

// 登记 + 激活:C:\...\xxx.sys -> 服务名 serviceName -> StartService
// 内部:CreateService(SERVICE_KERNEL_DRIVER) + StartService
// 注意:先试 OpenService,已存在则直接 StartService
DWORD LoadDriver(LPCWSTR sysPath, LPCWSTR serviceName, LPCWSTR displayName);

// 停:ControlService(SERVICE_CONTROL_STOP),不删账
DWORD StopDriver(LPCWSTR serviceName);

// 删:DeleteService,删账(应保证已停)
DWORD DeleteDriver(LPCWSTR serviceName);

// 查:OpenService + QueryServiceStatusEx,配置和状态一起带出
DWORD QueryDriver(LPCWSTR serviceName, PDRIVER_INFO info);

// 验签:WinVerifyTrust + 证书信息(先做 WinVerifyTrust 最小版)
DWORD VerifySignature(LPCWSTR filePath, LPBOOL isSigned);

// 枚举:EnumServicesStatusEx(SERVICE_DRIVER),输出到调用方分配的数组
// infos 传 NULL 时只返回数量(count 输出)
DWORD EnumDrivers(PDRIVER_INFO infos, LPDWORD count);

// 错误码 -> 中文说明(查表:5 / 577 / 52 / 1275 / 1058 / 1060 / 1073 / 193 / 31 ...)
LPCWSTR LoaderErrorText(DWORD errorCode);
