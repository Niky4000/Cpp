#include <iostream>
#include <vector>
#include <string>

struct Process {
    int pid;
    std::string name;
};

std::vector<Process> getProcesses();

#ifdef _WIN32
#include <windows.h>
#include <tlhelp32.h>

std::vector<Process> getProcesses() {
    std::vector<Process> result;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(snapshot, &pe)) {
        do {
            result.push_back({
                (int)pe.th32ProcessID,
                std::string(pe.szExeFile)
            });
        } while (Process32Next(snapshot, &pe));
    }

    CloseHandle(snapshot);
    return result;
}

#else
#include <dirent.h>
#include <cstring>
#include <algorithm>

std::vector<Process> getProcesses() {
    std::vector<Process> result;
    DIR* dir = opendir("/proc");

    if (!dir) return result;

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (std::all_of(entry->d_name,
                        entry->d_name + strlen(entry->d_name),
                        ::isdigit)) {

            result.push_back({
                std::stoi(entry->d_name),
                "unknown"
            });
        }
    }

    closedir(dir);
    return result;
}
#endif

// int main() {
//     auto processes = getProcesses();

//     for (const auto& p : processes) {
//         std::cout << p.pid << " : " << p.name << "\n";
//     }
// }