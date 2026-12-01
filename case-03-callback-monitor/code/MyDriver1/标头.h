#pragma once
#include <ntifs.h>
#define PROCESS_VM_OPERATION               (0x0008)  
#define PROCESS_VM_READ                    (0x0010)  
#define PROCESS_VM_WRITE                   (0x0020)
#define PROC_STRIP  (PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION)
#define THRE_STRIP  (THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME)

extern ULONG g_LauncherPid;
extern g_pid;

NTSYSAPI PCHAR NTAPI PsGetProcessImageFileName(PEPROCESS Process);

VOID NTAPI ProcessNotifyEx(PEPROCESS process, HANDLE processId, PPS_CREATE_NOTIFY_INFO createInfo);

BOOLEAN is_process(PVOID objection, POBJECT_TYPE ob_ty);

VOID ThreadNotify_be_callbacked(HANDLE ProcessId, HANDLE ThreadId, BOOLEAN Create);

NTSTATUS RegistryCallback_be_callbacked(PVOID callbackContext, PVOID Arguments, PVOID Arguments2);

NTSTATUS OB_registerCallback();

BOOLEAN Process_dealwith(PUNICODE_STRING fullpathname);