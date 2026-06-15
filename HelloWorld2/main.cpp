#include <iostream>
#include "src/Process.cpp"
#include "src/Inject.cpp"
#include "src/Hook.cpp"
#include "src/ProcessHook.cpp"
#include <thread>
#include <chrono>
#include <csignal>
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

void inject(int argc, const char *argv[]) {
    auto inject = std::make_unique<Inject>();
    inject->doInject(argc, argv);
    std::this_thread::sleep_for(std::chrono::milliseconds(20000));
    inject->freeLibrary();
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

void processList() {
    BYTE *buffer = (BYTE *) malloc(100000);
    free(buffer);

    auto process = std::make_unique<ProcessHook>();
    // process->getProcesses();
    // process->getProcessesNT();
    // process->removeHooks();
    // process->getProcessesNT();
}

int main(int argc, const char *argv[]) {
    // TIP Press <shortcut actionId="RenameElement"/> when your caret is at the <b>lang</b> variable name to see how CLion can help you rename it.
    signal(SIGFPE, handler);
    // findProcess();
    inject(argc, argv);
    // unInject(argc, argv);
    // hook();
    // processList();
    // auto dllPath = "C:\\GIT\\Cpp\\HelloDll\\cmake-build-debug\\libHelloDll.dll";
    // HMODULE dll = LoadLibraryA(dllPath);
    return 0;
    // TIP See CLion help at <a href="https://www.jetbrains.com/help/clion/">jetbrains.com/help/clion/</a>. Also, you can try interactive lessons for CLion by selecting 'Help | Learn IDE Features' from the main menu.
}
