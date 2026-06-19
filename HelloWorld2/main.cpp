#include <iostream>
#include <windows.h>
#include "src/Process.cpp"
#include "src/Inject.cpp"
#include "src/Hook.cpp"
#include "src/ProcessHook.cpp"
#include <thread>
#include <chrono>
#include <csignal>
#include <set>
// TIP To <b>Run</b> code, press <shortcut actionId="Run"/> or click the <icon src="AllIcons.Actions.Execute"/> icon in the gutter.

class Inject;

std::string getTimeStr(const char *format) {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm localTime = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&localTime, format);
    std::string str = oss.str();
    return str;
}

void findProcess() {
    int year = -1;
    int month = -1;
    int day = -1;
    while (true) {
        try {
            int year2 = atoi(getTimeStr("%Y").c_str());
            int month2 = atoi(getTimeStr("%m").c_str());
            int day2 = atoi(getTimeStr("%d").c_str());
            int hour2 = atoi(getTimeStr("%H").c_str());
            if (day == -1 || ((day2 > day || month2 > month || year2 > year) && hour2 == 23)) {
                day = day2;
                month = month2;
                year = year2;
                std::cout << getTimeStr("%Y-%m-%d %H:%M:%S") << " is current time!" << std::endl;
                // Process* process = new Process();
                auto process = std::make_unique<Process>();
                process->getProcessList();
                // delete process;
            }
        } catch (std::exception &e) {
            std::cout << e.what() << std::endl;
        } catch (...) {
            std::cout << "Unknown exception!" << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20000));
    }
}

void inject(std::string dllPath) {
    auto inject = std::make_unique<Inject>();
    while (true) {
        inject->doInject(dllPath);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    // std::this_thread::sleep_for(std::chrono::milliseconds(20000));
    // inject->freeLibrary();
}

void unInject(int argc, const char *argv[]) {
    auto inject = std::make_unique<Inject>();
    inject->freeLibrary();
}

void handler(int sig) {
    std::cout << "Signal caught: " << sig << std::endl;

    std::exit(1);
}

void hook() {
    auto hook = std::make_unique<Hook>();
    MessageBox(0, "Hello, World!!! Text!!!", "Hello, World!!! Caption!!!", MB_OK);
}

bool isRunningAsAdmin() {
    HANDLE hToken = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        return false;
    }
    TOKEN_ELEVATION elevation{};
    DWORD size = sizeof(elevation);
    BOOL ok = GetTokenInformation(hToken, TokenElevation, &elevation, sizeof(elevation), &size);
    CloseHandle(hToken);
    return ok && elevation.TokenIsElevated;
}

void processList() {
    BYTE *buffer = (BYTE *) malloc(100000);
    free(buffer);

    // auto process = std::make_unique<ProcessHook>();
    auto process = std::make_unique<Process>();
    // process->getProcesses();
    process->getProcessesNT(true);
    // process->removeHooks();
    // process->getProcessesNT();
}

int getIndexOf(std::vector<std::string> vec, std::string name) {
    auto it = std::find(vec.begin(), vec.end(), name);
    if (it != vec.end()) {
        size_t index = std::distance(vec.begin(), it);
        return index;
    } else {
        return -1;
    }
}

std::string getConfig(std::string arg, std::vector<std::string> argList) {
    int indexOf = getIndexOf(argList, arg);
    if (indexOf >= 0) {
        return argList.at(indexOf + 1);
    } else {
        return "";
    }
}

std::vector<std::string> getConfigList(std::string arg, std::vector<std::string> argList) {
    std::vector<std::string> list;
    int indexOf = getIndexOf(argList, arg);
    if (indexOf >= 0) {
        for (int i = indexOf; i < argList.size(); i++) {
            std::string value = argList.at(i);
            if (value.starts_with("-")) {
                break;
            } else {
                list.push_back(value);
            }
        }
    }
    return list;
}

int main(int argc, const char *argv[]) {
    // TIP Press <shortcut actionId="RenameElement"/> when your caret is at the <b>lang</b> variable name to see how CLion can help you rename it.
    std::vector<std::string> argList(argv, argv + argc);
    std::unordered_set<std::string> argSet(argList.begin(), argList.end());
    signal(SIGFPE, handler);
    if (argSet.contains("-fp")) {
        findProcess();
    } else if (argSet.contains("-j")) {
        // inject
        std::string dllPath = getConfig("-j", argList);
        inject(dllPath);
    } else if (argSet.contains("-uj")) {
        // uninject
        unInject(argc, argv);
    } else if (argSet.contains("-p")) {
        processList();
    } else if (argSet.contains("-isa")) {
        std::cout << (isRunningAsAdmin() ? "admin" : "user") << std::endl;
    }
    return 0;
}
