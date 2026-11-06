// ConsoleApplication1.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include <Windows.h>

#include <stdlib.h>

int main()
{
    int pid = 936;

    for (int i = 0; i < 5; i++)
    {
        printf("self=%lu target=%d\n", GetCurrentProcessId(), pid);

        HANDLE h = OpenProcess(PROCESS_VM_READ, FALSE, pid);
        printf("try %d: h=%p err=%lu\n", i, h, GetLastError());

        if (h)
        {
            char buf[10] = { 0 };
            SIZE_T got = 0;
            BOOL ok = ReadProcessMemory(h, (LPCVOID)0x7FFE0000, buf, 10, &got);
            printf("  read ok=%d err=%lu\n", ok, GetLastError());
            CloseHandle(h);
        }
        Sleep(1000);
    }

    system("pause");
}


