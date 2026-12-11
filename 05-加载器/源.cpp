#include "loader.h"
#include <stdio.h>
#include <wchar.h>
#include <io.h>
#include <fcntl.h>
// ------------------------------------------------------------
// Command-line front end.
// Usage:
//   loader_cli query  <serviceName>
//   loader_cli enum
//   loader_cli load   <sysPath> <serviceName> [displayName]
//   loader_cli stop   <serviceName>
//   loader_cli delete <serviceName>
//   loader_cli verify <filePath>
//
// Exit code = returned Win32 error code (0 = success).
// ------------------------------------------------------------

static int Usage()
{
    wprintf(L"usage:\n");
    wprintf(L"  loader_cli query  <serviceName>\n");
    wprintf(L"  loader_cli enum\n");
    wprintf(L"  loader_cli load   <sysPath> <serviceName> [displayName]\n");
    wprintf(L"  loader_cli stop   <serviceName>\n");
    wprintf(L"  loader_cli delete <serviceName>\n");
    wprintf(L"  loader_cli verify <filePath>\n");
    return 2;
}

static LPCWSTR StateText(DWORD state)
{
    switch (state) {
    case SERVICE_STOPPED:          return L"STOPPED";
    case SERVICE_START_PENDING:    return L"START_PENDING";
    case SERVICE_STOP_PENDING:     return L"STOP_PENDING";
    case SERVICE_RUNNING:          return L"RUNNING";
    case SERVICE_CONTINUE_PENDING: return L"CONTINUE_PENDING";
    case SERVICE_PAUSE_PENDING:    return L"PAUSE_PENDING";
    case SERVICE_PAUSED:           return L"PAUSED";
    default:                       return L"UNKNOWN";
    }
}

static int DoQuery(const wchar_t* name)
{
    DRIVER_INFO info = {};
    DWORD err = QueryDriver(name, &info);
    if (err != 0) {
        wprintf(L"QueryDriver failed: %lu (%s)\n", err, LoaderErrorText(err));
        return (int)err;
    }
    wprintf(L"ServiceName : %s\n", info.ServiceName);
    wprintf(L"DisplayName : %s\n", info.DisplayName);
    wprintf(L"ImagePath   : %s\n", info.ImagePath);
    wprintf(L"Type        : %lu\n", info.Type);
    wprintf(L"StartType   : %lu\n", info.StartType);
    wprintf(L"State       : %s\n", StateText(info.CurrentState));
    return 0;
}

static int DoEnum()
{
    //DWORD count = 0;
    //DWORD err = EnumDrivers(NULL, &count);
    //if (err) { wprintf(L"第一次调用err=%ul",err); return err; }


    //DRIVER_INFO* infos = (DRIVER_INFO*)malloc(count * sizeof(DRIVER_INFO));
    //if (!infos) { return ERROR_NOT_ENOUGH_MEMORY; }


    //DWORD cap = count;                        // 容量 = 总数
    //err = EnumDrivers(infos, &cap);
    //if (err != 0) {
    //    wprintf(L"EnumDrivers(count) failed: %lu (%s)\n", err, LoaderErrorText(err));
    //    return (int)err;
    //}
    //wprintf(L"driver services: %lu\n", count);

    // TODO: allocate count * sizeof(DRIVER_INFO), call EnumDrivers(infos, &count),
    //       print each, then free.
    DWORD count = 0;
    DWORD err = EnumDrivers(NULL, &count);
    if (err) { wprintf(L"第一次调用err=%ul\n", err); return err; }

    DRIVER_INFO* infos = (DRIVER_INFO*)malloc(count * sizeof(DRIVER_INFO));
    if (!infos) { return ERROR_NOT_ENOUGH_MEMORY; }

    DWORD cap = count;
    err = EnumDrivers(infos, &cap);
    if (err)
    {
        free(infos);
        //wprintf(L"第二次调用err=%ul\n");
        return err;
    }

    wprintf(L"total=%lu\n", count);
    for (DWORD i = 0; i < cap && i < 10; i++)
        wprintf(L"%lu %-32ls %-48ls state=%lu\n", i, infos[i].ServiceName, infos[i].DisplayName, infos[i].CurrentState);

    free(infos);

    return 0;
}

int wmain(int argc, wchar_t** argv)
{
    _setmode(_fileno(stdout), _O_U16TEXT);
    if (argc < 2) return Usage();

    if (wcscmp(argv[1], L"query") == 0 && argc >= 3) {
        return DoQuery(argv[2]);
    }
    if (wcscmp(argv[1], L"enum") == 0) {
        return DoEnum();
    }
    if (wcscmp(argv[1], L"load") == 0 && argc >= 4) {
        DWORD err = LoadDriver(argv[2], argv[3], argc >= 5 ? argv[4] : argv[3]);
        wprintf(L"LoadDriver: %lu (%s)\n", err, LoaderErrorText(err));
        return (int)err;
    }
    if (wcscmp(argv[1], L"stop") == 0 && argc >= 3) {
        DWORD err = StopDriver(argv[2]);
        wprintf(L"StopDriver: %lu (%s)\n", err, LoaderErrorText(err));
        return (int)err;
    }
    if (wcscmp(argv[1], L"delete") == 0 && argc >= 3) {
        DWORD err = DeleteDriver(argv[2]);
        wprintf(L"DeleteDriver: %lu (%s)\n", err, LoaderErrorText(err));
        return (int)err;
    }
    if (wcscmp(argv[1], L"verify") == 0 && argc >= 3) {
        BOOL signed_ = FALSE;
        DWORD err = VerifySignature(argv[2], &signed_);
        wprintf(L"VerifySignature: %lu (%s), signed=%d\n", err, LoaderErrorText(err), signed_);
        return (int)err;
    }
    return Usage();
}
