#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <winternl.h>
#include <set>
#include "../minhook/include/MinHook.h"

typedef NTSTATUS (NTAPI*pNtQuerySystemInformation)(SYSTEM_INFORMATION_CLASS, PVOID, ULONG, PULONG);

using NtQuerySystemInformation_t = int (WINAPI*)(SYSTEM_INFORMATION_CLASS, PVOID, ULONG, PULONG);

NtQuerySystemInformation_t originalNtQuerySystemInformation = nullptr;

static std::set<std::wstring> set={L"svchost.exe",L"firefox.exe"};

void modifyBuffer(PVOID buffer) {
    BYTE *ptr = (BYTE *) buffer;
    ULONG *lastOffset = 0;
    while (true) {
        // int k = 100;
        // int j = 10;
        // k -= j * 10;
        // int m = 100;
        // int y = m / k;
        auto spi = (SYSTEM_PROCESS_INFORMATION *) ptr;
        if (spi->ImageName.Buffer != nullptr //&& _wcsicmp(spi->ImageName.Buffer, L"svchost.exe") == 0
            && set.contains(spi->ImageName.Buffer)
            ) {
            if (spi->NextEntryOffset == 0) {
                *lastOffset = 0;
            } else {
                *lastOffset += spi->NextEntryOffset;
            }
        } else {
            lastOffset = &spi->NextEntryOffset;
        }
        // конец списка
        if (spi->NextEntryOffset == 0)
            break;

        // переход к следующему элементу
        ptr += spi->NextEntryOffset;
    }
}

int WINAPI HookedNtQuerySystemInformation(SYSTEM_INFORMATION_CLASS sysInfo, PVOID buffer, ULONG size, PULONG sizePtr) {
    NTSTATUS status = originalNtQuerySystemInformation(sysInfo, buffer, size, sizePtr);
    if (buffer != nullptr && sysInfo == SystemProcessInformation) {
        __try {
            modifyBuffer(buffer);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            std::cout << "Unknown exception!" << std::endl;
        }
        // try {
        //     modifyBuffer(buffer);
        // } catch (std::exception &e) {
        //     std::cout << e.what() << std::endl;
        // } catch (...) {
        //     std::cout << "Unknown exception!" << std::endl;
        // }
    }
    return status;
}

class ProcessHook {
private:
    void installHook() {
        MH_Initialize();
        auto ntdll = GetModuleHandleA("ntdll.dll");
        auto NtQuerySystemInformation = (pNtQuerySystemInformation) GetProcAddress(ntdll, "NtQuerySystemInformation");
        MH_CreateHook(
            reinterpret_cast<LPVOID>(NtQuerySystemInformation),
            reinterpret_cast<LPVOID>(&HookedNtQuerySystemInformation),
            reinterpret_cast<void **>(&originalNtQuerySystemInformation)
        );
        MH_EnableHook(reinterpret_cast<LPVOID>(NtQuerySystemInformation));
    }

    void removeHook() {
        auto ntdll = GetModuleHandleA("ntdll.dll");
        auto NtQuerySystemInformation = (pNtQuerySystemInformation) GetProcAddress(ntdll, "NtQuerySystemInformation");
        MH_DisableHook(reinterpret_cast<LPVOID>(NtQuerySystemInformation));
        MH_RemoveHook(reinterpret_cast<LPVOID>(NtQuerySystemInformation));
    }

public:


    void removeHooks() {
        removeHook();
    }

    int getProcesses() {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) {
            std::cout << "Snapshot failed\n";
            return 1;
        }
        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(PROCESSENTRY32);
        if (Process32First(snapshot, &pe)) {
            do {
                std::wcout << L"PID: " << pe.th32ProcessID << L" | Name: " << pe.szExeFile << std::endl;
            } while (
                Process32Next(snapshot, &pe)
            );
        }
        CloseHandle(snapshot);
        return 0;
    }

    ProcessHook();

    ~ProcessHook();
};

ProcessHook::ProcessHook() {
    installHook();
}

ProcessHook::~ProcessHook() {
    removeHook();
}
