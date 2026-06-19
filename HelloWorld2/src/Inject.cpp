#include <windows.h>
#include <stdio.h>
#include <iostream>
#include <tlhelp32.h>
#include <string>
#include <unordered_set>
#include "ProcessBean.h"

class Inject : public Process {
private:
    std::unordered_set<std::wstring> processNameSet = {L"procexp64.exe", L"Taskmgr.exe"};
    std::unordered_set<DWORD> processIdSet;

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

    BOOL UnloadRemoteDLL(HANDLE hProcess, DWORD pid, HMODULE hModule) {
        HMODULE localKernel32 = GetModuleHandleA("kernel32.dll");
        auto localFreeLibrary = (BYTE *) GetProcAddress(localKernel32, "FreeLibrary");
        uintptr_t offset = (uintptr_t) localFreeLibrary - (uintptr_t) localKernel32;
        HMODULE remoteKernel32 = FindModule(pid, L"KERNEL32.DLL");
        if (!remoteKernel32) return FALSE;
        auto remoteFreeLibrary = (LPTHREAD_START_ROUTINE) ((BYTE *) remoteKernel32 + offset);
        HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0, remoteFreeLibrary, hModule, 0, nullptr);
        if (!hThread) return FALSE;
        WaitForSingleObject(hThread, INFINITE);
        DWORD exitCode = 0;
        GetExitCodeThread(hThread, &exitCode);
        CloseHandle(hThread);
        return exitCode != 0;
    }

    BOOL UnloadRemoteDLL2(HANDLE hProcess, HMODULE hModule) {
        HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0, (LPTHREAD_START_ROUTINE) hModule, hModule, 0,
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

    void doInject(std::string dll) {
        std::unordered_map<DWORD, ProcessBean> processMap = Process::getProcessesNT();
        for (auto it = processIdSet.begin();
             it != processIdSet.end();) {
            if (!processMap.contains(*it)) {
                it = processIdSet.erase(it);
            } else {
                ++it;
            }
        }
        for (const auto [pid, processBean]: processMap) {
            if (processBean.name.length() == 0 || !processNameSet.contains(processBean.name)) {
                continue;
            }
            if (!pid) {
                // std::cout << "No such process!" << std::endl;
                continue;
            }
            if (processIdSet.contains(pid)) {
                // std::cout << "Already injected " << pid << "!" << std::endl;
                continue;
            }
            HANDLE hProcess = OpenProcess(
                PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                PROCESS_VM_READ, false, pid);
            if (!hProcess) {
                // std::cout << "OpenProcess failed!" << std::endl;
                continue;
            }
            HMODULE hMod = FindModule(pid, L"libHelloDll.dll");
            if (hMod) {
                processIdSet.insert(pid);
                continue;
            }
            long dwSize = 1 << 12;
            auto p = VirtualAllocEx(hProcess, nullptr, dwSize, MEM_COMMIT | MEM_RESERVE,PAGE_READWRITE);
            if (!p) {
                // std::cout << "VirtualAllocEx failed!" << std::endl;
                continue;
            }
            // auto dll = "C:\\GIT\\Cpp\\HelloDll\\cmake-build-debug-mingw\\libHelloDll.dll";
            // auto dll = "C:\\GIT\\Cpp\\HelloDll\\cmake-build-debug-visual-studio\\libHelloDll.dll";
            if (WriteProcessMemory(hProcess, p, dll.c_str(), strlen(dll.c_str()) + 1, nullptr)) {
                auto hThread = CreateRemoteThread(hProcess, nullptr, 0,
                                                  (LPTHREAD_START_ROUTINE) GetProcAddress(
                                                      GetModuleHandle("kernel32.dll"), "LoadLibraryA"), p, 0, nullptr);
                if (!hThread) {
                    // std::cout << "CRT failed: " << GetLastError() << std::endl;
                } else {
                    WaitForSingleObject(hThread, INFINITE);
                    DWORD exitCode = 0;
                    GetExitCodeThread(hThread, &exitCode);
                    // std::cout << "Exit code: " << std::hex << exitCode << std::endl;
                    BOOL b = VirtualFreeEx(hProcess, p, 0, MEM_RELEASE);
                    CloseHandle(hThread);
                    if (exitCode != 0) {
                        processIdSet.insert(pid);
                    }
                }
            }
            CloseHandle(hProcess);
        }
    }

    void freeLibrary() {
        // DWORD pid = findProcessId(L"notepad.exe");
        std::unordered_map<DWORD, ProcessBean> processMap = Process::getProcessesNT();
        for (const auto [pid, processBean]: processMap) {
            if (processBean.name.length() == 0 || !processNameSet.contains(
                    processBean.name)) {
                continue;
            }
            // DWORD pid = (DWORD) (ULONG_PTR) processBean.pid;
            // auto pid = findProcessId(L"procexp64.exe");
            if (!pid) {
                std::cout << "No such process!" << std::endl;
                continue;
            }
            if (!pid) {
                std::cout << "No such process!" << std::endl;
                continue;
            }
            HANDLE hProcess = OpenProcess(
                PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_READ, FALSE, pid);
            HMODULE hMod = FindModule(pid, L"libHelloDll.dll");
            if (hMod) {
                // if (UnloadRemoteDLL(hProcess, pid, hMod)) {
                // if (UnloadRemoteDLL2(hProcess, hMod)) {
                if (UnloadRemoteDLL(hProcess, hMod)) {
                    std::cout << "DLL unloaded\n";
                } else {
                    std::cout << "Unload failed: " << GetLastError() << std::endl;
                }
            }
            CloseHandle(hProcess);
        }
    }
};

Inject::Inject() {
}

Inject::~Inject() {
}
