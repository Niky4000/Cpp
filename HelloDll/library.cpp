#include "library.h"
#include <windows.h>
#include <iostream>
#include "src/ProcessHook.cpp"
#include <chrono>

extern "C" __declspec(dllexport)
int sum(int a, int b) {
    return a + b;
}

ProcessHook *processHook;

void hookProcessList() {
    processHook = new ProcessHook();
}

extern "C" __declspec(dllexport)
void unHookProcessList() {
    delete processHook;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    switch (ul_reason_for_call) {
        case DLL_PROCESS_ATTACH:
            // hello();
            // AddVectoredExceptionHandler(1, VectoredHandler);
            hookProcessList();
            break;

        case DLL_PROCESS_DETACH:
            unHookProcessList();
            break;
    }
    return TRUE;
}

void hello() {
    std::cout << "Hello, World!" << std::endl;
    MessageBox(0, "Hello, World!", "Hello, World!", MB_OK);
}
