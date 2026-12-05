#pragma once
#include <windows.h>
#include <string>

namespace auradesk {

class DesktopEmbedder {
public:
    // Attach window beneath desktop icons (WorkerW), behind SHELLDLL_DefView
    bool AttachToDesktopWorkerW(HWND hWndApp);

private:
    static BOOL CALLBACK FindWorkerWEnumProc(HWND hwnd, LPARAM lParam);
};

inline BOOL CALLBACK DesktopEmbedder::FindWorkerWEnumProc(HWND hwnd, LPARAM lParam) {
    const HWND defView = FindWindowExW(hwnd, nullptr, L"SHELLDLL_DefView", nullptr);
    if (defView) {
        *reinterpret_cast<HWND*>(lParam) = hwnd;
        return FALSE; // stop enumeration
    }
    return TRUE;
}

inline bool DesktopEmbedder::AttachToDesktopWorkerW(HWND hWndApp) {
    const HWND progman = FindWindowW(L"Progman", nullptr);
    if (!progman) return false;

    // Trigger Progman to spawn the worker window (the 0x052C message)
    SendMessageTimeoutW(progman, 0x052C, 0, 0, SMTO_NORMAL, 1000, nullptr);

    HWND workerW = nullptr;
    EnumWindows(FindWorkerWEnumProc, reinterpret_cast<LPARAM>(&workerW));

    if (!workerW) {
        // Fallback: send the message again and enumerate Progman children
        SendMessageTimeoutW(progman, 0x052C, 0, 0, SMTO_NORMAL, 1000, nullptr);
        EnumWindows(FindWorkerWEnumProc, reinterpret_cast<LPARAM>(&workerW));
    }
    if (!workerW) return false;

    if (!SetParent(hWndApp, workerW)) return false;

    const LONG_PTR style = WS_CHILD | WS_VISIBLE | WS_POPUP | WS_CLIPSIBLINGS;
    ::SetWindowLongPtrW(hWndApp, GWL_STYLE, style);

    RECT rc;
    GetClientRect(workerW, &rc);
    SetWindowPos(hWndApp, HWND_BOTTOM, 0, 0, rc.right, rc.bottom,
                 SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    return true;
}

} // namespace auradesk
