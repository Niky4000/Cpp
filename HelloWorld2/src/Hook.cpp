#include <windows.h>
#include "../minhook/include/MinHook.h"

using MessageBoxA_t = int (WINAPI*)(HWND, LPCSTR, LPCSTR, UINT);

MessageBoxA_t OriginalMessageBoxA = nullptr;

int WINAPI HookedMessageBoxA(HWND hWnd, LPCSTR text, LPCSTR caption, UINT type) {
    int ret = OriginalMessageBoxA(hWnd, "Hooked!", caption, type);
    return ret;
}

class Hook {
private:
    void installHook() {
        MH_Initialize();
        MH_CreateHook(
            reinterpret_cast<LPVOID>(&MessageBoxA),
            reinterpret_cast<LPVOID>(&HookedMessageBoxA),
            reinterpret_cast<void **>(&OriginalMessageBoxA)
        );
        MH_EnableHook(reinterpret_cast<LPVOID>(&MessageBoxA));
    }

public:
    Hook();

    ~Hook();
};

Hook::Hook() {
    installHook();
}

Hook::~Hook() {
}
