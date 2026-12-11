#include "标头.h"

OB_CALLBACK_REGISTRATION g_obregis = { 0 };
OB_OPERATION_REGISTRATION g_ops[2] = { 0 };

UNICODE_STRING g_Altitude = RTL_CONSTANT_STRING(L"370000");
extern PVOID g_callbackhandle;

//static ULONG g_tid = 0;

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
	/*if (OperationInformation->Operation == OB_OPERATION_HANDLE_CREATE &&
		OperationInformation->ObjectType == *PsProcessType)
	{

	}*/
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

	ULONG callerPid = (ULONG)(ULONG_PTR)PsGetCurrentProcessId();
	if (callerPid == g_pid || callerPid == g_LauncherPid)
		return OB_PREOP_SUCCESS;

	{
		ANSI_STRING callerName, csrssName;
		RtlInitString(&callerName, PsGetProcessImageFileName(PsGetCurrentProcess()));
		RtlInitString(&csrssName, "csrss.exe");
		if (RtlEqualString(&callerName, &csrssName, TRUE))
			return OB_PREOP_SUCCESS;
	}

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