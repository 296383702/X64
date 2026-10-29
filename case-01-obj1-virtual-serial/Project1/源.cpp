#include <windows.h>
#include <stdio.h>

#define IOCTL_OBJ1_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)

int main(void)
{
    DWORD ret = 0;

    HANDLE h = CreateFileW(L"\\\\.\\obj1", GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("CreateFile failed, err=%lu\n", GetLastError());
        system("pause");
        return 1;
    }
    printf("[user] opened\n");

    BOOL ok = DeviceIoControl(h, IOCTL_OBJ1_PING, NULL, 0, NULL, 0, &ret, NULL);
    printf("[user] DeviceIoControl -> %d, err=%lu\n", ok, GetLastError());
    DWORD written = 0;
    BOOL wok = WriteFile(h, "hello", 5, &written, NULL);
    printf("[user] WriteFile -> %d, written=%lu, err=%lu\n",
        wok, written, GetLastError());

    char buf[256] = { 0 };
    DWORD rd = 0;
    BOOL rok = ReadFile(h, buf, sizeof(buf), &rd, NULL);
    printf("[user] ReadFile -> %d, read=%lu, err=%lu, data=[%.*s]\n",
        rok, rd, GetLastError(), (int)rd, buf);

    CloseHandle(h);
    
    return 0;
}