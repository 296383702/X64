// ConsoleApplication1.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include <Windows.h>

int main()
{
    int pid =7284 ;
    HANDLE opre = OpenProcess(PROCESS_VM_READ, FALSE, (DWORD)pid);
    
    if (opre)
    {
        char buf[10] = { 0 };
        SIZE_T is = 0;
        BOOL isd = ReadProcessMemory(opre, (LPCVOID)0x7FFE0000, buf, 10, &is);
        DWORD ji = GetLastError();
        if (!isd)
        {
            printf("居然能读错");
        }
        printf("rpm ok=%d, got=%llu, err=%lu\n", isd, (unsigned long long)is, isd ? 0 : ji);
    }

    //============================================================================================

    LONG r;//结果码
    DWORD err;//错误码
    HKEY hKey = NULL;//键句柄
    DWORD disp = 0;//新建还是打开
    const WCHAR* sub = L"software\\k3RegText";//子键路径
    const WCHAR* val = L"probe";//键名
    const WCHAR* data = L"hello";//值数据

    printf("PID=%lu\n", GetCurrentProcessId());
    printf("press Enter to run registry ops...\n");
    getchar();

    r = RegCreateKeyExW(HKEY_CURRENT_USER, sub, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS,
        NULL, &hKey, &disp);
    err = GetLastError();
    printf("RegCreateKeyEx  r=%ld err=%lu disp=%lu\n", r, err, disp);
    if (r != ERROR_SUCCESS) { printf("stop.\n"); getchar(); return 1; }

    r = RegSetValueExW(hKey, val, 0, REG_SZ, (const BYTE*)data,
        (DWORD)((wcslen(data) + 1) * sizeof(WCHAR)));
    err = GetLastError();
    printf("RegSetValueEx   r=%ld err=%lu\n", r, err);

    r = RegDeleteValueW(hKey, val);
    err = GetLastError();
    printf("RegDeleteValue  r=%ld err=%lu\n", r, err);

    RegCloseKey(hKey);

    r = RegDeleteKeyW(HKEY_CURRENT_USER, sub);
    err = GetLastError();
    printf("RegDeleteKey    r=%ld err=%lu\n", r, err);

    printf("done. press Enter to exit...\n");
    getchar();


     std::cout << "Hello World!\n";
     return 0;
}

//#include <stdlib.h>
//
//int main()
//{
//    int pid = 936;
//
//    for (int i = 0; i < 5; i++)
//    {
//        printf("self=%lu target=%d\n", GetCurrentProcessId(), pid);
//
//        HANDLE h = OpenProcess(PROCESS_VM_READ, FALSE, pid);
//        printf("try %d: h=%p err=%lu\n", i, h, GetLastError());
//
//        if (h)
//        {
//            char buf[10] = { 0 };
//            SIZE_T got = 0;
//            BOOL ok = ReadProcessMemory(h, (LPCVOID)0x7FFE0000, buf, 10, &got);
//            printf("  read ok=%d err=%lu\n", ok, GetLastError());
//            CloseHandle(h);
//        }
//        Sleep(1000);
//    }
//
//    system("pause");
//}
