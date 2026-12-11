#include "54.h"


 


void EnqueueItem(ULONG Seq)
{
	//提升IRQL，初始化队列
    Queue_ITEM* Queueva = (Queue_ITEM*)ExAllocatePoolWithTag(NonPagedPool, sizeof(Queue_ITEM), 'DPCU');
	if (!Queueva)
	{
		DbgPrintEx(77, 0, "[DPC]:内存开辟失败");
		return;
	}
	Queueva->Seq = Seq;

	KeAcquireSpinLockAtDpcLevel(&DPC1);//假定在高irql，这里只锁
	InsertTailList(&g_QueueHead, &Queueva->Entry);//头插法
	KeReleaseSpinLockFromDpcLevel(&DPC1);
	
}

 PQueue_ITEM DequeueItem(VOID)
{
	PQueue_ITEM iteam = NULL;
	KIRQL oldIrql;

	KeAcquireSpinLock(&DPC1, &oldIrql);//提升irql，然后上锁
	if (!IsListEmpty(&g_QueueHead))
	{
		iteam = CONTAINING_RECORD(RemoveHeadList(&g_QueueHead), Queue_ITEM, Entry);//并非删表而是把队列的元素
		                                                                           //甩出去
	}

	KeReleaseSpinLock(&DPC1, oldIrql);

	return iteam;
}

 VOID TimerDpcRoutine(KDPC* dpc, PVOID DeferredContext, PVOID Systeamarg1, PVOID SysteamArg2)
{
	UNREFERENCED_PARAMETER(dpc);
	UNREFERENCED_PARAMETER(DeferredContext);
	UNREFERENCED_PARAMETER(Systeamarg1);
	UNREFERENCED_PARAMETER(SysteamArg2);

	EnqueueItem((ULONG)InterlockedIncrement(&g_seq));
	KeSetEvent(&g_WorkEvent, IO_NO_INCREMENT, FALSE);

}

VOID WorkThread(PVOID Context)
{
	UNREFERENCED_PARAMETER(Context);
	DbgPrintEx(77, 0, "[dbg]:k12 systeam thread start\n");

	for (;;)
	{
		KeWaitForSingleObject(&g_WorkEvent, Executive, KernelMode, FALSE, NULL);
		if (g_StopFlag != 0)
		{
			break;
		}

		for (;;)
		{
			PQueue_ITEM item = DequeueItem();
			if (item == NULL)
			{
				break;
			}
			DbgPrintEx(DPFLTR_IHVAUDIO_ID, 0, "[dbg]:夜深忽梦少年事，梦梦啼妆泪红阑干=%lu\n",item->Seq);
			ExFreePoolWithTag(item, 'DPCU');
		}
	}
	DbgPrintEx(77, 0, "[DBg]:线程掠过\n");
	PsTerminateSystemThread(STATUS_SUCCESS);
}