#include <windows.h>
#include <stdio.h>
#include <iostream>
#include <tlhelp32.h>
#include <string>

class Inject {
private:
    DWORD findProcessId(const std::wstring &processName) {
        PROCESSENTRY32W entry;
        entry.dwSize = sizeof(PROCESSENTRY32W);

        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

        if (Process32FirstW(snapshot, &entry)) {
            do {
                if (processName == entry.szExeFile) {
                    CloseHandle(snapshot);
                    return entry.th32ProcessID;
                }
            } while (Process32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return 0;
    }

    HMODULE FindModule(DWORD pid, const wchar_t *name) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        MODULEENTRY32W me;
        me.dwSize = sizeof(me);
        if (Module32FirstW(snap, &me)) {
            do {
                if (_wcsicmp(me.szModule, name) == 0) {
                    CloseHandle(snap);
                    return me.hModule; // remote HMODULE
                }
            } while (Module32NextW(snap, &me));
        }
        CloseHandle(snap);
        return nullptr;
    }

    BOOL UnloadRemoteDLL(HANDLE hProcess, HMODULE hModule) {
        HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0, (LPTHREAD_START_ROUTINE) FreeLibrary, hModule, 0,
                                            nullptr);
        if (!hThread)
            return FALSE;
        WaitForSingleObject(hThread, INFINITE);
        DWORD exitCode = 0;
        GetExitCodeThread(hThread, &exitCode);
        CloseHandle(hThread);
        return TRUE;
    }

public:
    Inject();

    ~Inject();

    void doInject(int argc, const char *argv[]) {
        // auto pid = findProcessId(L"notepad.exe");
        // auto pid = findProcessId(L"notepad++.exe");
        // auto pid = findProcessId(L"Taskmgr.exe");
        auto pid = findProcessId(L"procexp64.exe");
        if (!pid) {
            std::cout << "No such process!" << std::endl;
            return;
        }
        HANDLE hProcess = OpenProcess(PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_CREATE_THREAD, false, pid);
        if (!hProcess) {
            std::cout << "OpenProcess failed!" << std::endl;
            return;
        }
        long dwSize = 1 << 12;
        auto p = VirtualAllocEx(hProcess, nullptr, dwSize, MEM_COMMIT | MEM_RESERVE,PAGE_READWRITE);
        if (!p) {
            std::cout << "VirtualAllocEx failed!" << std::endl;
            return;
        }
        // auto dll = "C:\\GIT\\Cpp\\HelloDll\\cmake-build-debug-mingw\\libHelloDll.dll";
        auto dll = "C:\\GIT\\Cpp\\HelloDll\\cmake-build-debug-visual-studio\\libHelloDll.dll";
        if (WriteProcessMemory(hProcess, p, dll, strlen(dll) + 1, nullptr)) {
            auto hThread = CreateRemoteThread(hProcess, nullptr, 0,
                                              (LPTHREAD_START_ROUTINE) GetProcAddress(
                                                  GetModuleHandle("kernel32.dll"), "LoadLibraryA"), p, 0, nullptr);
            if (!hThread) {
                std::cout << "CRT failed: " << GetLastError() << std::endl;
            } else {
                WaitForSingleObject(hThread, INFINITE);
                DWORD exitCode = 0;
                GetExitCodeThread(hThread, &exitCode);
                std::cout << "Exit code: " << std::hex << exitCode << std::endl;
                WINBOOL b = VirtualFreeEx(hProcess, p, 0, MEM_RELEASE);
                CloseHandle(hThread);
            }
        }
        CloseHandle(hProcess);
    }

    void freeLibrary() {
        DWORD pid = findProcessId(L"notepad.exe");
        if (!pid) {
            std::cout << "No such process!" << std::endl;
            return;
        }
        HANDLE hProcess = OpenProcess(
            PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_READ, FALSE, pid);
        HMODULE hMod = FindModule(pid, L"libHelloDll.dll");
        if (hMod) {
            if (UnloadRemoteDLL(hProcess, hMod)) {
                std::cout << "DLL unloaded\n";
            } else {
                std::cout << "Unload failed: " << GetLastError() << std::endl;
            }
        }
        CloseHandle(hProcess);
    }
};

Inject::Inject() {
}

Inject::~Inject() {
}
