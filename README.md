# AuraDesk: Native C++ Interactive Desktop Wallpaper Engine & Productivity Hub

**Platform:** Windows 10 (Build 1903+) & Windows 11 (x64)
**Language:** C++20 (ISO/IEC 14882:2020)
**Compiler:** MSVC (Visual Studio 2022) / Clang-cl
**Build System:** CMake 3.20+ + vcpkg
**License:** MIT (internal use)

## 1. Overview

AuraDesk is a 100% native C++ interactive desktop wallpaper engine and productivity hub for Windows. Web-wrapper wallpapers (Chromium/CEF/WebView2) consume 40% to 70% CPU at idle and 150 MB to 500 MB RAM. AuraDesk targets:

- CPU Idle: `< 0.5%`
- CPU Active: `< 3%`
- RAM: `< 35 MB`

Rendering is event-driven. The screen repaints only on user interaction (click/keypress) or once per second for the clock. This keeps the system responsive and leaves performance headroom for other apps.

The window is injected into the Windows desktop layer (`WorkerW`), positioned beneath desktop icons but above the static wallpaper, without covering the Taskbar.

## 2. Phased Roadmap (5 Phases)

### Fase 1: Fondasi Win32, WorkerW Injection & DX11 Loop (Minggu 1)
- Target: bare C++ app attaches beneath Windows icons without covering Taskbar or Desktop Icons
- Deliverables:
  - `AttachToDesktopWorkerW()` function: Win32 Progman to WorkerW injection
  - DirectX 11 Device & SwapChain initialization
  - Event-driven loop (`MsgWaitForMultipleObjects`) + fullscreen detection (`GetForegroundWindow`) for auto-pause
- Success criteria: CPU idle 0.0% to 0.3% in Task Manager, RAM `< 35 MB`
- Files: `src/core/DesktopEmbedder.hpp`, `src/core/DX11Renderer.hpp`, `src/main.cpp`, `CMakeLists.txt`

### Fase 2: Interaktif Input Hook & Dasar Sistem Grid UI (Minggu 2)
- Target: mouse clicks and keyboard input penetrate `SHELLDLL_DefView` to the C++ app without disrupting desktop icon clicks
- Deliverables:
  - `WH_MOUSE_LL` & `WH_KEYBOARD_LL` with desktop icon hit-testing
  - Dear ImGui integration + font loading (`Plus Jakarta Sans`) and icons
  - 12-column layout with rounded-corner cards per the color palette
- Files: `docs/fase-2.md`, `src/core/InputHook.hpp`

### Fase 3: Implementasi Modul Produktivitas Inti & Penyimpanan JSON (Minggu 3-4)
- Target: build all interactive widgets and connect to local JSON storage
- Deliverables:
  - Digital clock, Workspace Switcher, Today's Focus (CRUD To-Do), Today's Schedule (active time detection), Sticky Notes (editable text)
  - Pomodoro Timer with custom ImGui DrawList circular progress and audio notification
  - Kanban Board (`Backlog`, `In Progress`, `Completed`) with drag-and-drop
- Files: `docs/fase-3.md`, `src/ui/widgets/`

### Fase 4: Analitik Visual, Kalender & Integrasi API Cuaca (Minggu 5)
- Target: data visualization widgets and async network connection
- Deliverables:
  - Custom drawing: Learning Activity Heatmap (6 months), Weekly Habit Tracker (7-day), Roadmap Progress Bars, Productivity Semi-circular Gauge
  - Dynamic Calendar module (leap year, month days, daily agenda)
  - `WinHTTP` thread for periodic weather data, off the UI thread
  - `ShellExecuteW` for the Quick Launch button
- Files: `docs/fase-4.md`, `services/WeatherService.hpp`

### Fase 5: Optimasi Memori, Fitur Tambahan & Packaging Rilis (Minggu 6)
- Target: stable 24/7 operation, multi-monitor support, easy distribution
- Deliverables:
  - Sidebar: Dark Mode, Privacy/Blur Mode, Settings Modal, JSON Export/Import Backup
  - Screen resolution changes (`WM_DISPLAYCHANGE`) and multi-monitor handling
  - Startup option via Registry (`HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`)
  - Static release build (`/MT`), single `AuraDesk.exe` (`< 3 MB`), no runtime deps
- Files: `docs/fase-5.md`, `src/`

## 3. Technical Architecture

### 3.1 WorkerW Integration Layer (Desktop Embedding)
```
+-------------------------------------------------------------------+
| Lapisan 1 (Paling Atas) : Jendela Aplikasi Aktif (Chrome, VSCode) |
+-------------------------------------------------------------------+
| Lapisan 2               : Desktop Icons (SHELLDLL_DefView)        |
+-------------------------------------------------------------------+
| Lapisan 3 (Target Kita) : WorkerW -> [HWND AuraDesk C++ App]      |
+-------------------------------------------------------------------+
| Lapisan 4 (Paling Bawah): Wallpaper Statis Asli Windows           |
+-------------------------------------------------------------------+
```
- `FindWindowW(L"Progman")`: locate the Progman window
- `SendMessageTimeoutW(0x052C)`: separate the worker window from the shell
- `EnumWindows`: find `WorkerW` behind `SHELLDLL_DefView`
- `SetParent(hWndApp, hWndWorkerW)` with `WS_CHILD | WS_VISIBLE | WS_POPUP`: embed the app

### 3.2 Event-Driven Render Loop
```
[Mulai Loop]
     |
     v
Apakah ada aplikasi lain Fullscreen / Maximized?
  | (Ya) --> Tidur (Sleep 1000ms) [CPU = 0.0%]
  | (Tidak)
  v
Tunggu event via MsgWaitForMultipleObjects() (timeout 1000ms untuk update detik jam)
     |
     +--> Ada input mouse / keyboard? --> Render 1 frame UI + simpan state jika berubah
     +--> Pomodoro timer berjalan? --> Update countdown & render 1 frame
     +--> Timeout 1 detik? --> Update teks jam digital & render 1 frame
```

### 3.3 Graphics (DirectX 11)
- `D3D11CreateDevice` + `IDXGIFactory` swapchain (2 buffers, R8G8B8A8_UNORM)
- `ID3D11DeviceContext::OMSetRenderTargets`: render to back buffer
- `ID3D11DeviceContext::ClearRenderTargetView`: warm cream background
- `Present`: flip to screen, VSYNC off, app-paced

### 3.4 Dear ImGui (Immediate-Mode GUI)
- Palette: Warm Cream / Sage Green / Earthy Pastel
- `ImGui::GetIO()`: font loading (`Plus Jakarta Sans`), icons (`Lucide / FontAwesome`)
- Widgets via `ImGui::Button()`, `ImGui::InputText()`, `ImGui::Checkbox()`, etc.
- `ImGui::GetIO().DisplaySize` scales to monitor resolution (`1920x1080`, `2560x1440`, dst.)

### 3.5 Data Persistence (`auradesk_data.json`)
- Debounced save, 2 seconds after the last change, to `%APPDATA%\AuraDesk\auradesk_data.json`
- Schema: settings, workspaces, tasks, schedules, projects, habits, sticky_notes, quick_launch, learning_logs

### 3.6 Input Forwarding (Mouse & Keyboard)
- Hooks: `WH_MOUSE_LL` + `WH_KEYBOARD_LL`
- Hit-test: cursor over `SHELLDLL_DefView` or `SysListView32` (empty desktop)
- Cursor over dashboard: forward `(x, y)` via `PostMessageW` to `hWndApp`
- Keyboard: forward key state when not over desktop icons

### 3.7 Network (Weather API)
- `WinHTTP` async GET to Open-Meteo / OpenWeatherMap
- Update interval: 30 minutes
- No bundled OpenSSL/cURL, Windows native library only

### 3.8 UI Layout (12-Column x 4-Row Responsive Grid)
- Adapts to any monitor resolution
- Themes: Light (`Warm Cream`, `Sage Green`, `Earthy Pastel`) / Dark (`Dark Slate/Charcoal`)
- Privacy/Blur Mode: one-click text masking for screen-sharing

## 4. Project Structure

```
AuraDesk/
├── CMakeLists.txt          # Build config (MSVC /O2 /GL /LTCG /SUBSYSTEM:WINDOWS)
├── vcpkg.json              # Dependencies (Dear ImGui, stb_truetype, etc.)
├── assets/
│   ├── fonts/
│   │   ├── PlusJakartaSans-Regular.ttf
│   │   ├── PlusJakartaSans-Bold.ttf
│   │   └── lucide-icons.ttf
│   └── sounds/
│       └── timer_done.wav
├── src/
│   ├── main.cpp            # Entry point & event-driven loop
│   ├── core/
│   │   ├── DesktopEmbedder.hpp    # Progman & WorkerW Win32
│   │   ├── InputHook.hpp          # Low-level mouse & keyboard forwarding
│   │   ├── DX11Renderer.hpp       # DirectX 11 & ImGui context
│   │   └── StorageManager.hpp     # Load/Save JSON & auto-backup
│   ├── services/
│   │   ├── WeatherService.hpp     # WinHTTP async weather fetcher
│   │   └── AppLauncher.hpp        # ShellExecuteW wrapper for Quick Launch
│   └── ui/
│       ├── Theme.hpp              # Light/Dark palette & ImGui styling
│       ├── MainDashboard.hpp      # Main grid layout & Sidebar
│       └── widgets/               # Per-card components
│           ├── ClockWeatherWidget.hpp
│           ├── WorkspaceWidget.hpp
│           ├── TodoWidget.hpp
│           ├── PomodoroWidget.hpp
│           ├── ScheduleWidget.hpp
│           ├── KanbanWidget.hpp
│           ├── CalendarWidget.hpp
│           ├── RoadmapGoalsWidget.hpp
│           ├── HabitHeatmapWidget.hpp
│           └── NotesLaunchWidget.hpp
└── docs/
    ├── prd.md                # Product Requirements Document
    ├── architecture.md         # WorkerW, event loop, tech stack
    ├── features.md             # 17 UI features, 4 rows + sidebar
    ├── storage.md              # JSON schema
    ├── roadmap.md              # 5-phase roadmap
    ├── fase-1.md               # Fase 1: WorkerW, DX11, event loop
    ├── fase-2.md               # Fase 2: Input Hook & Grid UI
    ├── fase-3.md               # Fase 3: Produktivitas & JSON Storage
    ├── fase-4.md               # Fase 4: Analitik & API Cuaca
    ├── fase-5.md               # Fase 5: Optimasi & Packaging
    └── fase-6.md               # Fase 6: Polish & Distribusi
```

## 5. Build Instructions

`cmake` is not installed in this environment. Install CMake 3.20+ and MSVC 2022 (or Clang-cl) to compile.

```powershell
# 1. Install vcpkg
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vcpkg.bat

# 2. Install dependencies
.\vcpkg\vcpkg install imgui stb tracy nlohmann-json

# 3. Configure & build
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=.../vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release

# 4. Run
.\AuraDesk.exe
```

## 6. Runtime Behavior

- Idle: CPU 0.0% to 0.3%, RAM `< 35 MB` (native C++, no framework overhead)
- Active: render 1 frame per mouse click, key press, or 1-second clock tick
- Fullscreen auto-pause: another app fullscreen stops rendering (`Sleep 1000ms`), resumes on exit
- Autosave: `%APPDATA%\AuraDesk\auradesk_data.json`, debounced 2s after last change
- Privacy mode: one-click blur/hide masks task text, notes, targets during screen-sharing
- Quick Launch: `ShellExecuteW(NULL, L"open", path, ...)`, no CMD window

## 7. Git Branching Strategy

Five phase branches plus a polish branch:

```
feat/1-fondasi-win32-dx11      Fase 1: Win32 + WorkerW + DX11
feat/2-input-hook-grid-ui      Fase 2: Input Hook & Grid UI
feat/3-widgets-json-storage    Fase 3: Produktivitas & JSON Storage
feat/4-visual-weather-launcher Fase 4: Analitik & API Cuaca
feat/5-memory-packaging        Fase 5: Optimasi & Packaging
feat/6-docs-polish             Fase 6: Polish & Distribusi
main                           Docs + merged fase 1
```

Commits use the global git identity:
```
user.name: satriazoid
user.email: satriaalfa77@gmail.com
```
No `Co-Authored-By` lines.

## 8. Success Criteria (per PRD)

| Metric            | Target                     |
|-------------------|----------------------------|
| CPU Idle          | `< 0.5%`                   |
| CPU Active        | `< 3%`                     |
| RAM Usage         | `< 35 MB`                  |
| Render Loop       | Event-driven, 1s timeout   |
| Fullscreen Pause  | Auto-pause on other app    |
| WorkerW Injection | Below icons, no Taskbar    |

Source: `Product_Requirements_Document_PRD_Native_C++_Interactive_Desktop.md`
