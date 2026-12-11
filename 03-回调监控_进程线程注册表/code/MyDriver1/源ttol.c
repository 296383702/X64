#include "标头.h"

 UNICODE_STRING g_Altitude1 = RTL_CONSTANT_STRING(L"380000");
 LARGE_INTEGER  g_regCookie = { 0 };
extern ULONG g_pid;
UNICODE_STRING g_TargetImageName = RTL_CONSTANT_STRING(L"CMD.exe");


NTSTATUS RegistryCallback_be_callbacked(PVOID callbackContext,PVOID Arguments,PVOID Arguments2)
{
	UNREFERENCED_PARAMETER(callbackContext); 
	ULONG pid;
	REG_NOTIFY_CLASS c = (REG_NOTIFY_CLASS)(LONG_PTR)Arguments;

	if (g_pid == 0)
	{
		return STATUS_SUCCESS;
	}

	pid = (ULONG)(ULONG_PTR)PsGetCurrentProcessId();
	if (pid != g_pid)
	{
		return STATUS_SUCCESS;
	}
	//清除不配对的进程

	switch (c)
	{
		case RegNtPreCreateKeyEx:
		{
			PREG_CREATE_KEY_INFORMATION_V1 info_create = (PREG_CREATE_KEY_INFORMATION_V1)Arguments2;
			if (info_create != NULL && info_create->CompleteName != NULL)
			{
				DbgPrintEx(77, 0, "[k3]:create_reg pid=%lu,key=%wZ\n", pid, info_create->CompleteName);
				
			}
			break;
		}
		case RegNtPreSetValueKey:
		{
			PREG_SET_VALUE_KEY_INFORMATION info = (PREG_SET_VALUE_KEY_INFORMATION)Arguments2;
			if (info != NULL && info->ValueName != NULL)
			{
				DbgPrintEx(77, 0, "[k3]:create_reg pid=%lu,value=%wZ,type=%lu,size=%lu\n",
					pid, info->ValueName, info->Type, info->DataSize);
			}
			break;
			//return STATUS_ACCESS_DENIED;
		}
		case RegNtPreDeleteValueKey:
		{
			PREG_DELETE_VALUE_KEY_INFORMATION info = (PREG_DELETE_VALUE_KEY_INFORMATION)Arguments2;
			if (info != NULL && info->ValueName != NULL)
			{
				DbgPrintEx(77, 0, "[k3]:create_reg pid=%lu,value=%wZ\n", pid, info->ValueName);
				//return STATUS_ACCESS_DENIED;
			}
			break;
		}
		case RegNtPreDeleteKey:
		{
			DbgPrintEx(77, 0, "[k3]:虽然但是没有参数可填充，那就用pid(%lu)当个遮羞布吧. \n", pid);
			break;
		}

	default:
		break;
	}
	return STATUS_SUCCESS;
}

VOID ThreadNotify_be_callbacked(HANDLE ProcessId, HANDLE ThreadId, BOOLEAN Create)
{
	ULONG pid = (ULONG)(ULONG_PTR)ProcessId;
	ULONG tid = (ULONG)(ULONG_PTR)ThreadId;

	if (g_pid != pid || g_pid == 0)
	{
		return;
	}
	if (Create)
	{
		DbgPrintEx(77, 0, "[线程回调_Create]：进程pid=%lu,线程tid=%lu。\n", pid, tid);
	}
	else
	{
		DbgPrintEx(77, 0, "[线程回调_Exit]：进程pid=%lu,线程tid=%lu。\n", pid, tid);
	}

}

BOOLEAN is_process(PVOID objection, POBJECT_TYPE ob_ty)
{
	//开始考虑判断传来的就是线程还是进程
	if (g_pid == 0) return FALSE;
	PEPROCESS processZ = NULL;
	if (ob_ty == *PsProcessType)
	{
		processZ = (PEPROCESS)objection;
	}
	else if (ob_ty == *PsThreadType)
	{
		processZ = IoThreadToProcess((PETHREAD)objection);
	}
	else
	{
		return FALSE;
	}
	return (PsGetProcessId(processZ) == (HANDLE)(LONG_PTR)g_pid);
}

BOOLEAN Process_dealwith(PUNICODE_STRING fullpathname)
{
	UNICODE_STRING base;
	USHORT i,start,chars;

	if (!(fullpathname && fullpathname->Buffer && fullpathname->Length))
	{
		return FALSE;
	}

	//WCHAR* ji = base.Buffer = fullpathname->Buffer;
	//chars = fullpathname->Length / sizeof(WCHAR);
	//start = 0;

	//for ( i = 0; i < chars; i++)
	//{
	//	if (ji[i] == L'\\')
	//	{
	//		start = (USHORT)(i + 1);
	//	}

	//}
	base = *fullpathname;
	PWCH ji = fullpathname->Buffer;
	for (i = 0; i < fullpathname->Length / sizeof(WCHAR); i++)
	{
		if (ji[i] == L'\\')
		{
			base.Buffer = &ji[i + 1];
			base.Length = fullpathname->Length - (i +1 ) * sizeof(WCHAR);
			base.MaximumLength = base.Length;
		}
	}

	return RtlCompareUnicodeString(&base, &g_TargetImageName, TRUE) == 0;

	/*if (!(fullpathname && fullpathname->Buffer && fullpathname->Length))
	{
		base.Buffer = fullpathname->Buffer;
		base.Length = fullpathname->Length;
		base.MaximumLength = fullpathname->MaximumLength;

		WCHAR* ji = (CHAR*)base.Buffer = fullpathname->Buffer;
		for (i = 0; i < fullpathname->Length / sizeof(WCHAR); i++)
		{
			
			if (ji[i] == L'\\')
			{
				base.Buffer = &ji[i];
			}
			i++;
		}

		DbgPrintEx(77, 0, "[DBG]:虽然但是名字没传进来\n");
		return FALSE;
	}*/
	
}


VOID NTAPI ProcessNotifyEx(PEPROCESS process,HANDLE processId,PPS_CREATE_NOTIFY_INFO createInfo)
{
	UNREFERENCED_PARAMETER(process);

	if (createInfo != NULL)
	{
		DbgPrintEx(77, 0, "[dbg]:进程回调创建：pid=%lu\n", (ULONG)(ULONG_PTR)processId);
		if (Process_dealwith(createInfo->ImageFileName))
		{
			g_pid = (ULONG)(ULONG_PTR)processId;
			g_LauncherPid = (ULONG)(ULONG_PTR)createInfo->ParentProcessId;
		}
		DbgPrintEx(77,0,"[dbg]:进程回调创建：pid=%lu,PEProcessId=%lu\n", g_pid, 
			(ULONG)(ULONG_PTR)processId);
	}
	else
	{
		if ((ULONG)(ULONG_PTR)processId == g_pid)
		{
			g_pid = 0;
			g_LauncherPid = 0;
		}
		DbgPrintEx(77, 0, "[dbg]:进程回调回家吃饭：pid=%lu\n", g_pid);
	}
	
	createInfo->CreationStatus;
}