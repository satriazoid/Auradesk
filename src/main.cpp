#include "core/DesktopEmbedder.hpp"
#include "core/DX11Renderer.hpp"
#include "core/InputHook.hpp"
#include "core/StorageManager.hpp"
#include "ui/MainDashboard.hpp"
#include "ui/Theme.hpp"

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <windows.h>
#include <cstdint>
#include <chrono>

namespace {
constexpr wchar_t kClassName[] = L"AuraDeskWindow";
constexpr wchar_t kWindowTitle[] = L"AuraDesk";
constexpr DWORD kLoopTimeoutMs = 1000;

auradesk::DX11Renderer g_renderer;
auradesk::InputHook g_inputHook;
auradesk::Theme g_theme;
auradesk::MainDashboard g_dashboard;
bool g_attached = false;
bool g_fullscreenPaused = false;
bool g_rendering = true;
bool g_imguiInit = false;

using Clock = std::chrono::steady_clock;
Clock::time_point g_lastRender{};
LARGE_INTEGER g_freq{};
LARGE_INTEGER g_lastCounter{};
float g_cpuPercent = 0.0f;
ULONGLONG g_lastIdle = 0;
ULONGLONG g_lastKernel = 0;
ULONGLONG g_lastUser = 0;
} // namespace

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static bool IsFullscreenWindow(HWND hwnd) {
    RECT winRect{};
    if (!GetWindowRect(hwnd, &winRect)) return false;

    const HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{ .cbSize = sizeof(mi) };
    if (!GetMonitorInfoW(monitor, &mi)) return false;

    const RECT& monitorRect = mi.rcMonitor;
    return winRect.left == monitorRect.left &&
           winRect.top == monitorRect.top &&
           winRect.right == monitorRect.right &&
           winRect.bottom == monitorRect.bottom;
}

static void MeasureCpu() {
    FILETIME idle, kernel, user;
    if (!GetSystemTimes(&idle, &kernel, &user)) return;

    ULONGLONG idleMs = (static_cast<ULONGLONG>(idle.dwHighDateTime) << 32) | idle.dwLowDateTime;
    ULONGLONG kernelMs = (static_cast<ULONGLONG>(kernel.dwHighDateTime) << 32) | kernel.dwLowDateTime;
    ULONGLONG userMs = (static_cast<ULONGLONG>(user.dwHighDateTime) << 32) | user.dwLowDateTime;

    if (g_lastIdle == 0) {
        g_lastIdle = idleMs;
        g_lastCounter.QuadPart = 0;
        QueryPerformanceCounter(&g_lastCounter);
        return;
    }

    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const double elapsedSec =
        double(now.QuadPart - g_lastCounter.QuadPart) / double(g_freq.QuadPart);

    if (elapsedSec < 0.05) return;

    const ULONGLONG idleDelta = idleMs - g_lastIdle;
    const ULONGLONG totalDelta = (kernelMs + userMs) - (g_lastKernel + g_lastUser);
    const ULONGLONG busyDelta = totalDelta - idleDelta;

    if (totalDelta > 0) {
        g_cpuPercent = 100.0f * (float(busyDelta) / float(totalDelta));
    }

    g_lastIdle = idleMs;
    g_lastCounter = now;
    g_lastKernel = kernelMs;
    g_lastUser = userMs;
}

static void RenderFrame() {
    const auto now = Clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - g_lastRender).count() < 16) {
        return;
    }
    g_lastRender = now;
    g_renderer.BeginFrame();

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("AuraDesk", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
                 ImGuiWindowFlags_NoBringToFrontOnFocus);

    g_dashboard.Draw(g_theme,
                     static_cast<int>(ImGui::GetIO().DisplaySize.x),
                     static_cast<int>(ImGui::GetIO().DisplaySize.y));

    ImGui::End();
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    g_renderer.EndFrame();
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (g_imguiInit && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
        return true;
    }
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        if (g_attached && wParam != SIZE_MINIMIZED) {
            g_renderer.Resize(LOWORD(lParam), HIWORD(lParam));
            g_rendering = true;
        }
        return 0;
    case WM_DISPLAYCHANGE:
        g_rendering = true;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

[[maybe_unused]] static void UseWndProc() { (void)&WndProc; }

static bool RegisterWindowClass() {
    WNDCLASSEXW wc{
        .cbSize = sizeof(wc),
        .style = CS_HREDRAW | CS_VREDRAW,
        .lpfnWndProc = WndProc,
        .hInstance = GetModuleHandleW(nullptr),
        .hCursor = LoadCursorW(nullptr, reinterpret_cast<LPCWSTR>(IDC_ARROW)),
        .hbrBackground = nullptr,
        .lpszClassName = kClassName,
    };
    return RegisterClassExW(&wc) != 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    QueryPerformanceFrequency(&g_freq);
    LARGE_INTEGER initCounter;
    QueryPerformanceCounter(&initCounter);
    g_lastCounter = initCounter;

    auradesk::StorageManager::Instance().Load();

    if (!RegisterWindowClass()) return 1;

    const HWND hwnd = CreateWindowExW(
        0, kClassName, kWindowTitle,
        WS_POPUP,
        0, 0, 1920, 1080,
        nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) return 1;

    if (!g_renderer.Initialize(hwnd, 1920, 1080)) return 1;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(1920.0f, 1080.0f);
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_renderer.Device(), g_renderer.Context());
    g_imguiInit = true;

    auradesk::DesktopEmbedder embedder;
    g_attached = embedder.AttachToDesktopWorkerW(hwnd);

    g_inputHook.Register(hwnd);
    SetPropW(GetDesktopWindow(), L"AuraDeskHwnd", hwnd);

    MSG msg;
    bool running = true;

    while (running) {
        const HWND foreground = GetForegroundWindow();
        const bool fullscreen = foreground && foreground != hwnd && IsFullscreenWindow(foreground);

        if (fullscreen != g_fullscreenPaused) {
            g_fullscreenPaused = fullscreen;
            if (fullscreen) g_rendering = false;
            else g_rendering = true;
        }

        const DWORD waitResult = MsgWaitForMultipleObjectsEx(
            0, nullptr, kLoopTimeoutMs, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

        if (waitResult == WAIT_OBJECT_0) {
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    running = false;
                    break;
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }

        if (!running) break;

        MeasureCpu();
        auradesk::StorageManager::Instance().Tick();

        if (g_rendering && !g_fullscreenPaused) {
            RenderFrame();
        }
    }

    auradesk::StorageManager::Instance().Save();
    g_inputHook.Unregister();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    g_renderer.Shutdown();
    return 0;
}