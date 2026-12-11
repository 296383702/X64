#include <ntifs.h>
#define PROCESS_VM_OPERATION               (0x0008)  
#define PROCESS_VM_READ                    (0x0010)  
#define PROCESS_VM_WRITE                   (0x0020)
#define PROC_STRIP  (PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION)
#define THRE_STRIP  (THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME)

OB_CALLBACK_REGISTRATION g_obregis = { 0 };
OB_OPERATION_REGISTRATION g_ops[2] = { 0 };

static UNICODE_STRING g_Altitude = RTL_CONSTANT_STRING(L"370000");
static PVOID g_callbackhandle = NULL;
static ULONG g_pid = 936;

BOOLEAN is_process(PVOID objection,POBJECT_TYPE ob_ty)
{
	//开始考虑判断传来的就是线程还是进程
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

OB_PREOP_CALLBACK_STATUS PreOperation(
	_In_ PVOID RegistrationContext,
	_Inout_ POB_PRE_OPERATION_INFORMATION OperationInformation
)
{
	//从这里起就是内核托过来的消息了，这里是数据较真的检验侧
	UNREFERENCED_PARAMETER(RegistrationContext);

	ACCESS_MASK* pDesired = NULL;
	if (OperationInformation->Operation == OB_OPERATION_HANDLE_CREATE)
	{
		pDesired = &OperationInformation->Parameters->CreateHandleInformation.DesiredAccess;
	}
	else if (OperationInformation->Operation == OB_OPERATION_HANDLE_DUPLICATE)
	{
		pDesired = &OperationInformation->Parameters->DuplicateHandleInformation.DesiredAccess;
	}
	else
	{
		return OB_PREOP_SUCCESS;//留白，伟大无需多言

	}
	if (OperationInformation->Operation == OB_OPERATION_HANDLE_CREATE &&
		OperationInformation->ObjectType == *PsProcessType)
	{
		DbgPrintEx(77, 0, "[OB] enter pid=%lu desired=%08x\n",
			(ULONG)(ULONG_PTR)PsGetProcessId((PEPROCESS)OperationInformation->Object),
			OperationInformation->Parameters->CreateHandleInformation.DesiredAccess);
	}
	//这一块先获取传过来的数据权限
	ACCESS_MASK strip = 0;
	if (OperationInformation->ObjectType == *PsProcessType)
	{
		strip = *pDesired & PROC_STRIP;
	}

	else if (OperationInformation->ObjectType == *PsThreadType)
	{
		strip = *pDesired & THRE_STRIP;
	}
    //通过&的方式把传过来权限给澄出来

	if (strip == 0)
	{
		return OB_PREOP_SUCCESS;
	}
	
	if (!is_process(OperationInformation->Object, OperationInformation->ObjectType))
	{
		return OB_PREOP_SUCCESS;
	}
	
	*pDesired &= ~strip;

	return OB_PREOP_SUCCESS;
}

NTSTATUS OB_registerCallback()
{
	NTSTATUS status;
	g_ops[0].ObjectType = PsProcessType;
	g_ops[0].PostOperation = NULL;
	g_ops[0].PreOperation = PreOperation;
	g_ops[0].Operations = OB_OPERATION_HANDLE_CREATE | OB_OPERATION_HANDLE_DUPLICATE;
	//进程初始化确权

	g_ops[1].ObjectType = PsThreadType;
	g_ops[1].PostOperation = NULL;
	g_ops[1].PreOperation = PreOperation;
	g_ops[1].Operations = OB_OPERATION_HANDLE_CREATE | OB_OPERATION_HANDLE_DUPLICATE;
	//线程初始化确权

	g_obregis.Altitude = g_Altitude;
	g_obregis.Version = OB_FLT_REGISTRATION_VERSION;
	g_obregis.RegistrationContext = NULL;
	g_obregis.OperationRegistrationCount = 2;
	g_obregis.OperationRegistration = g_ops;
	//回调结构体块的总设定

	status = ObRegisterCallbacks(&g_obregis, &g_callbackhandle);

	return status;
}



VOID D_Unload(PDRIVER_OBJECT pDriver)
{
	if (g_callbackhandle)
	{
		ObUnRegisterCallbacks(g_callbackhandle);
		g_callbackhandle = NULL;
	}
	if (g_pid)
	{
		g_pid = 0;
	}
	DbgPrintEx(77, 0, "可是代价是什么呢？\r\n");
}

NTSTATUS DriverEntry(PDRIVER_OBJECT pDriver, PUNICODE_STRING pReg)
{
	NTSTATUS status = OB_registerCallback();
	if (!NT_SUCCESS(status))
	{
		DbgPrintEx(77, 0, "[OB回调死了]");
		return status;
	}
	DbgPrintEx(77, 0, "[OB回调即将结束]");
	pDriver->DriverUnload = D_Unload;
	DbgPrintEx(77, 0, "[OB v2] 回调注册成功\n");
	return STATUS_SUCCESS;
}

//if (!NT_SUCCESS(status))
//{
//	return status;
//}
