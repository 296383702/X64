#include "标头.h"

ULONG g_LauncherPid = 0;
ULONG g_pid = 2700;
PVOID g_callbackhandle = 0;
extern UNICODE_STRING g_Altitude1;
extern LARGE_INTEGER  g_regCookie ;

VOID D_Unload(PDRIVER_OBJECT pDriver)
{

	if (g_regCookie.QuadPart)
	{
		CmUnRegisterCallback(g_regCookie);
		g_regCookie.QuadPart = 0;
	}

	PsRemoveCreateThreadNotifyRoutine(ThreadNotify_be_callbacked);
	if (g_pid)
	{
		g_pid = 0;
	}
	if (g_callbackhandle)
	{
		ObUnRegisterCallbacks(g_callbackhandle);
		g_callbackhandle = NULL;
	}
	NTSTATUS status = PsSetCreateProcessNotifyRoutineEx(ProcessNotifyEx, TRUE);
	if (!NT_SUCCESS(status))
	{
		DbgPrintEx(77, 0, "进程回调注销失败\n");
	}


	DbgPrintEx(77, 0, "驱动结束？\r\n");
}

NTSTATUS DriverEntry(PDRIVER_OBJECT pDriver, PUNICODE_STRING pReg)
{
	NTSTATUS status;
	status = PsSetCreateProcessNotifyRoutineEx(ProcessNotifyEx, FALSE);
	if (!NT_SUCCESS(status))
	{
		DbgPrintEx(77, 0, "[dbg]_进程回调失败0x%08X\n", (ULONG)status);
		return status;
	}

	status = OB_registerCallback();
	if (!NT_SUCCESS(status))
	{
		PsSetCreateProcessNotifyRoutineEx(ProcessNotifyEx, TRUE);
		DbgPrintEx(77, 0, "[OB回调死了]");
		return status;
	}

	status = PsSetCreateThreadNotifyRoutine(ThreadNotify_be_callbacked);
	if (!NT_SUCCESS(status))
	{
		DbgPrintEx(77, 0, "[dbg]_线程回调失败0x%08X\n", (ULONG)status);
		
		ObUnRegisterCallbacks(g_callbackhandle);
		PsSetCreateProcessNotifyRoutineEx(ProcessNotifyEx, TRUE);
		g_callbackhandle = NULL;
		return status;
	}

	status = CmRegisterCallbackEx(RegistryCallback_be_callbacked, &g_Altitude1,
		pDriver, NULL, &g_regCookie, NULL);
	if (!NT_SUCCESS(status))
	{
		DbgPrintEx(77, 0, "[dbg]_注册回调失败0x%08X\n", (ULONG)status);
		PsRemoveCreateThreadNotifyRoutine(ThreadNotify_be_callbacked);
		ObUnRegisterCallbacks(g_callbackhandle);
		PsSetCreateProcessNotifyRoutineEx(ProcessNotifyEx, TRUE);
		g_callbackhandle = NULL;
		return status;
	}

	

	DbgPrintEx(77, 0, "[回调即将结束]");
	pDriver->DriverUnload = D_Unload;
	return STATUS_SUCCESS;
}

//if (!NT_SUCCESS(status))
//{
//	return status;
//}
