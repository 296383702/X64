#include "54.h"

volatile LONG g_StopFlag;
KEVENT        g_WorkEvent;
KTIMER        g_Timer;
LONG          g_seq;
KSPIN_LOCK DPC1;
LIST_ENTRY    g_QueueHead;
KDPC        g_Dpc;
PVOID       g_SystemThread;
HANDLE      g_ThreadHandle;

VOID D_Unload(PDRIVER_OBJECT pDriver)
{
	LARGE_INTEGER timeout;
	UNREFERENCED_PARAMETER(pDriver);

	KeCancelTimer(&g_Timer);
	KeFlushQueuedDpcs();

	InterlockedExchange(&g_StopFlag, 1);
	KeSetEvent(&g_WorkEvent, IO_NO_INCREMENT, FALSE);
	if (g_SystemThread != NULL)
	{
		timeout.QuadPart = -((LONGLONG)500 * 10000);
		KeWaitForSingleObject(g_SystemThread, Executive, KernelMode, FALSE, &timeout);
		ObDereferenceObject(g_SystemThread);
		g_SystemThread = NULL;

	}

	if (g_ThreadHandle != NULL) {
		ZwClose(g_ThreadHandle);
		g_ThreadHandle = NULL;
	}

	for (;;) {
		PQueue_ITEM item = DequeueItem();
		if (item == NULL) {
			break;
		}
		ExFreePoolWithTag(item, 'DPCU');
	}

	DbgPrintEx(77, 0, "可是代价是什么呢？\r\n");
}

NTSTATUS DriverEntry(PDRIVER_OBJECT pDriver, PUNICODE_STRING pReg)
{
	NTSTATUS status;
	UNREFERENCED_PARAMETER(pReg);

	KeInitializeSpinLock(&DPC1);//初始化锁
	InitializeListHead(&g_QueueHead);//初始化数据头
	KeInitializeEvent(&g_WorkEvent, SynchronizationEvent, FALSE);//初始化事件
	KeInitializeTimer(&g_Timer);//初始化时钟滴答
	KeInitializeDpc(&g_Dpc, TimerDpcRoutine, NULL);//初始化DPC

	status = PsCreateSystemThread(&g_ThreadHandle, THREAD_ALL_ACCESS, NULL, NULL, NULL, WorkThread, NULL);
	if (!NT_SUCCESS(status))
	{
		return status;//起线程
	}

	status = ObReferenceObjectByHandle(g_ThreadHandle, THREAD_ALL_ACCESS,
		*PsThreadType, KernelMode,
		&g_SystemThread, NULL);//伟大无需多言

	if (!NT_SUCCESS(status)) {
		ZwClose(g_ThreadHandle);
		g_ThreadHandle = NULL;
		return status;
	}

	LARGE_INTEGER doe;
    doe.QuadPart= -((LONGLONG)500 * 10000);
	KeSetTimerEx(&g_Timer, doe, 500, &g_Dpc);

	DbgPrintEx(DPFLTR_IHVAUDIO_ID, 0, "[dbg-k12]_自刎归天\n");

	pDriver->DriverUnload = D_Unload;
	return STATUS_SUCCESS;
}

//if (!NT_SUCCESS(status))
//{
//	return status;
//}
