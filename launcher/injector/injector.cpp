// Winner. Client injector helper.
// Usage: injector.exe <pid> <dll-path>
// Plain LoadLibraryW injection: allocate memory in the target process,
// write the DLL path, and start a remote thread at LoadLibraryW.
// No anti-cheat bypass techniques of any kind.
//
// Exit codes: 0 ok, 1 usage, 2 open process, 3 alloc, 4 write,
//             5 remote thread, 6 load failed/timeout, 7 dll not found.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void printError(const char* what) {
    std::printf("%s failed (error %lu)\n", what, GetLastError());
}

int wmain(int argc, wchar_t* argv[]) {
    if (argc != 3) {
        std::printf("Usage: injector.exe <pid> <dll-path>\n");
        return 1;
    }
    DWORD pid = static_cast<DWORD>(wcstoul(argv[1], nullptr, 10));
    const wchar_t* dllPath = argv[2];
    if (pid == 0) {
        std::printf("Invalid pid\n");
        return 1;
    }
    if (GetFileAttributesW(dllPath) == INVALID_FILE_ATTRIBUTES) {
        std::printf("DLL not found\n");
        return 7;
    }

    HANDLE process = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
            PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!process) {
        printError("OpenProcess");
        return 2;
    }

    SIZE_T pathBytes = (wcslen(dllPath) + 1) * sizeof(wchar_t);
    LPVOID remotePath = VirtualAllocEx(process, nullptr, pathBytes,
                                       MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remotePath) {
        printError("VirtualAllocEx");
        CloseHandle(process);
        return 3;
    }

    if (!WriteProcessMemory(process, remotePath, dllPath, pathBytes, nullptr)) {
        printError("WriteProcessMemory");
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        CloseHandle(process);
        return 4;
    }

    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    auto loadLibraryW = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(kernel32, "LoadLibraryW"));
    HANDLE thread = CreateRemoteThread(process, nullptr, 0, loadLibraryW,
                                       remotePath, 0, nullptr);
    if (!thread) {
        printError("CreateRemoteThread");
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        CloseHandle(process);
        return 5;
    }

    DWORD wait = WaitForSingleObject(thread, 30000);
    DWORD exitCode = 0;
    GetExitCodeThread(thread, &exitCode); // LoadLibraryW return value (module handle, truncated)
    CloseHandle(thread);
    VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
    CloseHandle(process);

    if (wait != WAIT_OBJECT_0 || exitCode == 0) {
        std::printf("DLL failed to load in the target process\n");
        return 6;
    }
    std::printf("Injected OK\n");
    return 0;
}
