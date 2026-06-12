#include <cstdio>
#include <memory>
#include <array>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstdlib>
#include <windows.h>
#include <tlhelp32.h>
#include <winternl.h>

#define DEBUG

#pragma comment(lib, "ntdll.lib")

class Process {
private:
    std::string WStringToString(const std::wstring &wstr) {
        if (wstr.empty())
            return "";

        int sizeNeeded = WideCharToMultiByte(
            CP_UTF8,
            0,
            wstr.c_str(),
            (int) wstr.size(),
            nullptr,
            0,
            nullptr,
            nullptr
        );

        std::string result(sizeNeeded, 0);

        WideCharToMultiByte(
            CP_UTF8,
            0,
            wstr.c_str(),
            (int) wstr.size(),
            &result[0],
            sizeNeeded,
            nullptr,
            nullptr
        );

        return result;
    }

    typedef NTSTATUS (NTAPI*pNtQueryInformationProcess)(
        HANDLE,
        PROCESSINFOCLASS,
        PVOID,
        ULONG,
        PULONG);

    std::string GetProcessCommandLine(DWORD pid) {
        HANDLE hProcess = OpenProcess(
            PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
            FALSE,
            pid
        );

        if (!hProcess)
            return "";

        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");

        auto NtQueryInformationProcess =
                (pNtQueryInformationProcess) GetProcAddress(
                    ntdll,
                    "NtQueryInformationProcess"
                );

        PROCESS_BASIC_INFORMATION pbi;

        NTSTATUS status = NtQueryInformationProcess(
            hProcess,
            ProcessBasicInformation,
            &pbi,
            sizeof(pbi),
            nullptr
        );

        if (status != 0) {
            CloseHandle(hProcess);
            return "";
        }

        PEB peb;

        if (!ReadProcessMemory(
            hProcess,
            pbi.PebBaseAddress,
            &peb,
            sizeof(peb),
            nullptr)) {
            CloseHandle(hProcess);
            return "";
        }

        RTL_USER_PROCESS_PARAMETERS procParams;

        if (!ReadProcessMemory(
            hProcess,
            peb.ProcessParameters,
            &procParams,
            sizeof(procParams),
            nullptr)) {
            CloseHandle(hProcess);
            return "";
        }

        std::vector<wchar_t> buffer(
            procParams.CommandLine.Length / sizeof(wchar_t) + 1
        );

        if (!ReadProcessMemory(
            hProcess,
            procParams.CommandLine.Buffer,
            buffer.data(),
            procParams.CommandLine.Length,
            nullptr)) {
            CloseHandle(hProcess);
            return "";
        }

        CloseHandle(hProcess);

        return WStringToString(std::wstring(buffer.data()));
    }

    std::string exec(const char *cmd) {
        std::array<char, 128> buffer;
        std::string result;

        FILE *pipe = popen(cmd, "r");
        if (!pipe)
            return "";

        while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
            result += buffer.data();
        }

        pclose(pipe);
        return result;
    }

    std::string getWinApiProcessList() {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

        std::string result = "";
        if (snapshot == INVALID_HANDLE_VALUE) {
            std::cout << "Failed to create snapshot\n";
            return result;
        }

        PROCESSENTRY32 pe;
        pe.dwSize = sizeof(PROCESSENTRY32);

        if (Process32First(snapshot, &pe)) {
            do {
                std::string cmd = GetProcessCommandLine(pe.th32ProcessID);
                std::wcout
                        << L"PID: " << pe.th32ProcessID
                        << L" | Name: " << pe.szExeFile
                        << std::endl;
                result += pe.szExeFile;
                result.append(cmd);
                result += "\n";
            } while (Process32Next(snapshot, &pe));
        }

        CloseHandle(snapshot);
        return result;
    }

    bool isThereTargetProcess(const std::string *data, const char *processToFind, const char *command) {
        std::string token;
        std::stringstream ss(*data);
        bool exists = false;

        // Разбиваем строку по запятой
        while (std::getline(ss, token, '\n')) {
            if (token.find(processToFind) != std::string::npos) {
                exists = true;
            }
        }
        if (!exists) {
            // std::system(command);

            STARTUPINFOA si{};
            PROCESS_INFORMATION pi{};
            si.cb = sizeof(si);
            std::string cmd(command);
            bool ok = CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, FALSE,
                                     DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &si, &pi);
            if (ok) {
                std::cout << processToFind << " was launched!" << std::endl;
            }else {
                std::cout << processToFind << " launching was failed!" << std::endl;
            }
        } else {
            std::cout << processToFind << " wasn't launched bacause it exists!" << std::endl;
        }

        return false;
    }

public:
    Process(/* args */);

    ~Process();

    void getProcessList() {
#ifdef _WIN32
        std::string data = exec("wmic process get Processid,Commandline");
        // std::string data = getWinApiProcessList();
        // isThereTargetProcess(&data, "SimpleHttpServer.jar", "start javaw -jar c:/tmp/http/SimpleHttpServer.jar -port 7662");
        // isThereTargetProcess(&data, "jutil.jar", "start javaw -jar c:/tmp/http/jutil.jar");
        // isThereTargetProcess(&data, "restart.jar", "start javaw -jar c:/tmp/http/restart.jar");

        isThereTargetProcess(&data, "SimpleHttpServer.jar", "javaw -jar c:/tmp/http/SimpleHttpServer.jar -port 7662");
        isThereTargetProcess(&data, "jutil.jar", "javaw -jar c:/tmp/http/jutil.jar");
        isThereTargetProcess(&data, "restart.jar", "javaw -jar c:/tmp/http/restart.jar");

#else
        std::string data = exec("ps -eo pid,user,args --cols=9999");
        isThereTargetProcess(
            data, "java -jar /home/me/GIT/NetUtils/SimpleHttpServer/target/SimpleHttpServer.jar -port 7662 &");
#endif
    }
};

Process::Process(/* args */) {
}

Process::~Process() {
    std::cout << "Process was destroyed!" << std::endl;
}
