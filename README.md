# AuraDesk — Native C++ Interactive Desktop Wallpaper Engine & Productivity Hub

**Platform:** Windows 10 (Build 1903+) & Windows 11 (x64)  
**Language:** C++20 (ISO/IEC 14882:2020)  
**Compiler:** MSVC (Visual Studio 2022) / Clang-cl  
**Build System:** CMake 3.20+ + vcpkg  
**License:** MIT (internal use)

---

## 1. Overview

AuraDesk is a **100% native C++** interactive desktop wallpaper engine and productivity hub for Windows. Unlike web-wrapper based wallpapers (Chromium/CEF/WebView2) that consume `40%–70%` CPU at idle and `150 MB–500 MB` RAM, AuraDesk targets:

- **CPU Idle:** `< 0.5%`
- **CPU Active:** `< 3%`
- **RAM:** `< 35 MB`

The architecture uses **Event-Driven Rendering** — the screen only repaints when user interaction occurs (click/keypress) or every 1 second for clock updates. This keeps the system responsive while preserving maximum performance for other applications.

The app injects its window into the Windows Desktop Window Manager layer (`WorkerW`) — positioned **beneath desktop icons** but **above the static wallpaper**, without covering the Taskbar.

---

## 2. Phased Roadmap (5 Structured Phases)

### **Fase 1 — Fondasi Win32, WorkerW Injection & DX11 Loop** (Minggu 1)
- **Target:** Bare C++ app attaches beneath Windows icons without covering Taskbar or Desktop Icons
- **Deliverables:**
  - `AttachToDesktopWorkerW()` function — Win32 Progman → WorkerW injection
  - DirectX 11 Device & SwapChain initialization
  - Event-Driven Loop (`MsgWaitForMultipleObjects`) + fullscreen window detection (`GetForegroundWindow`) for auto-pause
- **Success Criteria:** CPU idle `0.0% – 0.3%` in Task Manager, RAM `< 35 MB`
- **Files:** `src/core/DesktopEmbedder.hpp`, `src/core/DX11Renderer.hpp`, `src/main.cpp`, `CMakeLists.txt`

### **Fase 2 — Interaktif Input Hook & Dasar Sistem Grid UI** (Minggu 2)
- **Target:** Mouse clicks and keyboard input penetrate `SHELLDLL_DefView` to C++ app without disrupting desktop icon clicks
- **Deliverables:**
  - `WH_MOUSE_LL` & `WH_KEYBOARD_LL` implementation with desktop icon hit-testing
  - Dear ImGui integration + font loading (`Plus Jakarta Sans`) and icons
  - 12-column layout creation with rounded-corner cards per color palette design
- **Files:** `docs/fase-2.md`, `src/core/InputHook.hpp`

### **Fase 3 — Implementasi Modul Produktivitas Inti & Penyimpanan JSON** (Minggu 3–4)
- **Target:** Build all interactive widgets and connect to local JSON storage
- **Deliverables:**
  - Digital clock, Workspace Switcher, Today's Focus (CRUD To-Do), Today's Schedule (active time detection), Sticky Notes (editable text)
  - Pomodoro Timer with custom ImGui DrawList for circular progress and audio notification
  - Kanban Board (`Backlog`, `In Progress`, `Completed`) with drag-and-drop functionality
- **Files:** `docs/fase-3.md`, `src/ui/widgets/`

### **Fase 4 — Analitik Visual, Kalender & Integrasi API Cuaca** (Minggu 5)
- **Target:** Complete data visualization widgets and async network connection
- **Deliverables:**
  - Custom drawing for: Learning Activity Heatmap (6 months), Weekly Habit Tracker (7-day), Roadmap Progress Bars, Productivity Semi-circular Gauge
  - Dynamic Calendar module (leap year calculation, month days, daily agenda)
  - Separate thread using `WinHTTP` for periodic weather city data without blocking UI thread
  - `ShellExecuteW` integration for Quick Launch button
- **Files:** `docs/fase-4.md`, `services/WeatherService.hpp`

### **Fase 5 — Optimasi Memori, Fitur Tambahan & Packaging Rilis** (Minggu 6)
- **Target:** Ensure stable 24/7 operation, multi-monitor support, and easy distribution
- **Deliverables:**
  - Complete Sidebar: Dark Mode, Privacy/Blur Mode, Settings Modal, JSON Export/Import Backup
  - Screen resolution changes (`WM_DISPLAYCHANGE`) and multi-monitor handling
  - Windows Startup option via Registry (`HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`)
  - Release compilation static (`/MT`) producing single `AuraDesk.exe` binary (`< 3 MB`) without additional runtime dependencies
- **Files:** `docs/fase-5.md`, `src/`

---

## 3. Technical Architecture

### 3.1 WorkerW Integration Layer (Desktop Embedding)
```
+-------------------------------------------------------------------+
| Lapisan 1 (Paling Atas) : Jendela Aplikasi Aktif (Chrome, VSCode) |
+-------------------------------------------------------------------+
| Lapisan 2               : Desktop Icons (SHELLDLL_DefView)        |
+-------------------------------------------------------------------+
| Lapisan 3 (Target Kita) : WorkerW -> [HWND AuraDesk C++ App]    |
+-------------------------------------------------------------------+
| Lapisan 4 (Paling Bawah): Wallpaper Statis Asli Windows          |
+-------------------------------------------------------------------+
```
- `FindWindowW(L"Progman")` — locate Progman window
- `SendMessageTimeoutW(0x052C)` — separate worker window from shell
- `EnumWindows` — find `WorkerW` behind `SHELLDLL_DefView`
- `SetParent(hWndApp, hWndWorkerW)` + `WS_CHILD | WS_VISIBLE | WS_POPUP` — embed app

### 3.2 Event-Driven Render Loop
```
[Mulai Loop]
     │
     ▼
Apakah ada aplikasi lain Fullscreen / Maximized?
  │ (Ya)──► Tidur (Sleep 1000ms) [CPU = 0.0%]
  │ (Tidak)
  ▼
Tunggu Event via MsgWaitForMultipleObjects() (Timeout = 1000ms untuk update detik jam)
     │
     ├──► Ada Input Mouse / Keyboard? ──► Render 1 Frame UI + Simpan State jika berubah
     ├──► Pomodoro Timer Sedang Berjalan? ──► Update Countdown & Render 1 Frame
     └──► Timeout 1 Detik Tercapai? ──► Update Teks Jam Digital & Render 1 Frame
```

### 3.3 Graphics (DirectX 11)
- `D3D11CreateDevice` + `IDXGIFactory` swapchain (2 buffers, R8G8B8A8_UNORM)
- `ID3D11DeviceContext::OMSetRenderTargets` — render to back buffer
- `ID3D11DeviceContext::ClearRenderTargetView` — warm cream background
- `Present` — flip to screen (VSYNC disabled, app-controlled pacing)

### 3.4 Dear ImGui (Immediate-Mode GUI)
- Custom styling: Warm Cream / Sage Green / Earthy Pastel palette
- `ImGui::GetIO()` — font loading (`Plus Jakarta Sans`), icon (`Lucide / FontAwesome`)
- All UI widgets built via `ImGui::Button()`, `ImGui::InputText()`, `ImGui::Checkbox()`, etc.
- `ImGui::GetIO().DisplaySize` responsive to monitor resolution (`1920×1080`, `2560×1440`, dst.)

### 3.5 Data Persistence (`auradesk_data.json`)
- All data saved automatically (*debounced save* 2 seconds after changes) to `%APPDATA%\AuraDesk\auradesk_data.json`
- JSON schema: settings, workspaces, tasks, schedules, projects, habits, sticky_notes, quick_launch, learning_logs

### 3.6 Input Forwarding (Mouse & Keyboard)
- Low-level hooks: `WH_MOUSE_LL` + `WH_KEYBOARD_LL`
- Hit-testing: check if cursor over `SHELLDLL_DefView` or `SysListView32` (desktop kosong)
- If cursor over dashboard: forward `(x, y)` via `PostMessageW` to `hWndApp`
- Keyboard hook: forward key state to app when not over desktop icons

### 3.7 Network (Weather API)
- `WinHTTP` — async HTTP GET request to Open-Meteo / OpenWeatherMap
- Interval update: 30 menit
- No bundle OpenSSL/cURL — uses Windows native library only

### 3.8 UI Layout (12-Column × 4-Row Responsive Grid)
- Adapts to any monitor resolution automatically
- Themes: Light (`Warm Cream`, `Sage Green`, `Earthy Pastel`) / Dark (`Dark Slate/Charcoal`)
- Privacy/Blur Mode: one-click text masking during screen-sharing/presentations

---

## 4. Project Structure

```
AuraDesk/
├── CMakeLists.txt          # Build config (MSVC /O2 /GL /LTCG /SUBSYSTEM:WINDOWS)
├── vcpkg.json              # Dependency manager (Dear ImGui, stb_truetype, etc.)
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
│   │   └── StorageManager.hpp     # Load/Save JSON & Auto-backup
│   ├── services/
│   │   ├── WeatherService.hpp     # WinHTTP async weather fetcher
│   │   └── AppLauncher.hpp        # Wrapper ShellExecuteW untuk Quick Launch
│   └── ui/
│       ├── Theme.hpp              # Palet warna Light/Dark & styling ImGui
│       ├── MainDashboard.hpp      # Grid layout utama & Sidebar
│       └── widgets/               # Komponen modular per kartu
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
    ├── prd.md                # Product Requirements Document (full)
    ├── architecture.md         # WorkerW, event loop, tech stack
    ├── features.md             # 17 UI features across 4 rows + sidebar
    ├── storage.md              # JSON schema (settings, workspaces, tasks, etc.)
    ├── roadmap.md              # 5-phase roadmap
    ├── fase-1.md               # Fase 1 feature doc (WorkerW, DX11, event loop)
    ├── fase-2.md               # Fase 2: Input Hook & Grid UI
    ├── fase-3.md               # Fase 3: Produktivitas & JSON Storage
    ├── fase-4.md               # Fase 4: Analitik & API Cuaca
    ├── fase-5.md               # Fase 5: Optimasi & Packaging
    └── fase-6.md               # Fase 6: Polish & Distribusi
```

---

## 5. Build Instructions (Manual — cmake not installed in this env)

```powershell
# 1. Install vcpkg
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vx64-windows.exe

# 2. Install dependencies
.\vcpkg\install Dearimgui stb_truetype nlohmann_json winhttp

# 3. Configure & build with CMake
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=.../vcpkg/scripts/vcpkg.cmake
cmake --build . --config Release

# 4. Run
.\AuraDesk.exe
```

> **Note:** This environment lacks `cmake` binary; install CMake 3.20+ and MSVC 2022 or Clang-cl to compile.

---

## 6. Runtime Behavior

- **Idle:** CPU `0.0% – 0.3%`, RAM `< 35 MB` (native C++, no framework overhead)
- **Active (interaction):** Render 1 frame on mouse click / key press / 1-second clock tick
- **Fullscreen auto-pause:** When another app goes fullscreen → render stops (`Sleep 1000ms`), resumes when app exits fullscreen
- **Data autosave:** `%APPDATA%\AuraDesk\auradesk_data.json` — debounced 2s after last change
- **Privacy mode:** One-click blur/hide — masks task text, notes, targets during screen-sharing
- **Quick Launch:** `ShellExecuteW(NULL, L"open", path, ...)` — native app execution without CMD

---

## 7. Git Branching Strategy

Development split into **5 phases** plus a polish branch:

```
feat/1-fondasi-win32-dx11   ← Fase 1: Win32 + WorkerW + DX11 (ini)
feat/2-input-hook-grid-ui   ← Fase 2: Input Hook & Grid UI
feat/3-widgets-json-storage ← Fase 3: Produktivitas & JSON Storage
feat/4-visual-weather-launcher ← Fase 4: Analitik & API Cuaca
feat/5-memory-packaging     ← Fase 5: Optimasi & Packaging
feat/6-docs-polish          ← Fase 6: Polish & Distribusi
main                        ← Docs only (prd.md, architecture.md, features.md, storage.md, roadmap.md)
```

All commits use global git identity:
```
user.name: satriazoid
user.email: satriaalfa77@gmail.com
```
No `Co-Authored-By: Claude` lines added.

---

## 8. Success Criteria (per PRD)

| Metric                | Target          |
|-----------------------|-----------------|
| CPU Idle              | `< 0.5%`        |
| CPU Active            | `< 3%`          |
| RAM Usage             | `< 35 MB`       |
| Render Loop           | Event-driven (1s timeout) |
| Fullscreen Pause      | Auto-pause when other app fullscreen |
| WorkerW Injection     | Below icons, no Taskbar coverage |

--- 

*Generated from PRD: Product_Requirements_Document_PRD_Native_C++_Interactive_Desktop.md*