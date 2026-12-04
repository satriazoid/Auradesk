# AuraDesk Phased Roadmap

Development is structured into **5 structured phases** to allow stability testing and memory usage verification at each stage.

## Fase 1: Fondasi Win32, WorkerW Injection & DirectX 11 Loop (Minggu 1)
- **Target**: Create bare C++ app that successfully attaches beneath Windows 10/11 desktop icons without covering Taskbar or Desktop Icons
- **Deliverables**:
  - `AttachToDesktopWorkerW()` function implementation
  - DirectX 11 Device & SwapChain initialization
  - Event-Driven Loop (`MsgWaitForMultipleObjects`) + fullscreen window detection (`GetForegroundWindow`) for auto-pause
  - **Success Criteria**: CPU usage at idle proven `0.0% - 0.3%` in Task Manager

## Fase 2: Interaktif Input Hook & Dasar Sistem Grid UI (Minggu 2)
- **Target**: Ensure mouse clicks and keyboard input can penetrate `SHELLDLL_DefView` layer to C++ app without disrupting desktop icon click functions
- **Deliverables**:
  - `WH_MOUSE_LL` & `WH_KEYBOARD_LL` implementation with desktop icon hit-testing
  - **Dear ImGui** integration + font loading (`Plus Jakarta Sans`) and icons
  - 12-column layout creation with rounded-corner cards per color palette design

## Fase 3: Implementasi Modul Produktivitas Inti & Penyimpanan JSON (Minggu 3–4)
- **Target**: Build all interactive widgets and connect to local JSON storage
- **Deliverables**:
  - Digital clock, Workspace Switcher, Today's Focus (CRUD To-Do), Today's Schedule (with active time detection), and Sticky Notes (editable text)
  - **Pomodoro Timer** with custom ImGui DrawList for circular progress and audio notification
  - **Kanban Board** (`Backlog`, `In Progress`, `Completed`) with drag-and-drop functionality

## Fase 4: Analitik Visual, Kalender & Integrasi API Cuaca (Minggu 5)
- **Target**: Complete data visualization widgets and async network connection
- **Deliverables**:
  - Custom drawing for: Learning Activity Heatmap (6 months), Weekly Habit Tracker (7-day), Roadmap Progress Bars, and Productivity Semi-circular Gauge
  - Dynamic Calendar module (leap year calculation, month days, daily agenda)
  - Separate thread using `WinHTTP` for periodic weather city data without blocking UI thread
  - `ShellExecuteW` integration for Quick Launch button

## Fase 5: Optimasi Memori, Fitur Tambahan & Packaging Rilis (Minggu 6)
- **Target**: Ensure stable 24/7 operation, multi-monitor support, and easy distribution
- **Deliverables**:
  - Complete Sidebar: Dark Mode, Privacy/Blur Mode, Settings Modal, JSON Export/Import Backup
  - Screen resolution changes (`WM_DISPLAYCHANGE`) and multi-monitor handling
  - Windows Startup option via Registry (`HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`)
  - Release compilation static (`/MT`) producing single `AuraDesk.exe` binary (`< 3 MB`) without additional runtime dependencies