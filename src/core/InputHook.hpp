#pragma once
#include <windows.h>

namespace auradesk {

class InputHook {
public:
    InputHook();
    ~InputHook();

    bool Register(HWND hWndApp);
    void Unregister();

    // Hit-test: return true if cursor is over desktop (SHELLDLL_DefView / SysListView32)
    static bool HitTestDesktop(POINT pt);

private:
    static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

    HHOOK m_mouseHook;
    HHOOK m_keyboardHook;
    HWND m_hWndApp;
};

inline InputHook::InputHook()
    : m_mouseHook(nullptr), m_keyboardHook(nullptr), m_hWndApp(nullptr) {}

inline InputHook::~InputHook() {
    Unregister();
}

inline bool InputHook::Register(HWND hWndApp) {
    m_hWndApp = hWndApp;
    m_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, MouseProc, GetModuleHandleW(nullptr), 0);
    m_keyboardHook = SetWindowsHookExW(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandleW(nullptr), 0);
    return m_mouseHook && m_keyboardHook;
}

inline void InputHook::Unregister() {
    if (m_mouseHook) { UnhookWindowsHookEx(m_mouseHook); m_mouseHook = nullptr; }
    if (m_keyboardHook) { UnhookWindowsHookEx(m_keyboardHook); m_keyboardHook = nullptr; }
}

inline bool InputHook::HitTestDesktop(POINT pt) {
    HWND progman = FindWindowW(L"Progman", nullptr);
    if (!progman) return false;

    HWND defView = FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr);
    if (!defView) return false;

    HWND listView = FindWindowExW(defView, nullptr, L"SysListView32", nullptr);
    if (!listView) return false;

    RECT rc;
    if (!GetWindowRect(listView, &rc)) return false;
    return PtInRect(&rc, pt) != FALSE;
}

inline LRESULT CALLBACK InputHook::MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        MSLLHOOKSTRUCT* info = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);
        POINT pt = info->pt;
        if (!HitTestDesktop(pt)) {
            // Forward to app window via PostMessage
            HWND app = reinterpret_cast<HWND>(GetPropW(GetDesktopWindow(), L"AuraDeskHwnd"));
            if (app) {
                PostMessageW(app, WM_MOUSEMOVE, wParam, MAKELPARAM(pt.x, pt.y));
            }
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

inline LRESULT CALLBACK InputHook::KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        HWND app = reinterpret_cast<HWND>(GetPropW(GetDesktopWindow(), L"AuraDeskHwnd"));
        if (app) {
            PostMessageW(app, wParam, wParam, lParam);
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

} // namespace auradesk