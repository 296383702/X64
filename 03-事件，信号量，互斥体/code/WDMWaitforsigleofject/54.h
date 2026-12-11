#pragma once
#include <ntifs.h>
extern KSPIN_LOCK DPC1;
extern LIST_ENTRY    g_QueueHead;
extern KEVENT      g_WorkEvent;
extern volatile LONG g_StopFlag;
extern LONG          g_seq;

typedef struct _Queue_ITEM
{
	LIST_ENTRY Entry;
	ULONG Seq;
}Queue_ITEM, * PQueue_ITEM;

 void EnqueueItem(ULONG Seq);

 PQueue_ITEM DequeueItem(VOID);

VOID WorkThread(PVOID Context);

 VOID TimerDpcRoutine(KDPC* dpc, PVOID DeferredContext, PVOID Systeamarg1, PVOID SysteamArg2);