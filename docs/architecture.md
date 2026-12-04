# AuraDesk Architecture Documentation

## 1. Window Integration Architecture

### 1.1 WorkerW Injection Layering
The application integrates with the Windows Desktop Window Manager using a four-layer architecture:

```
Layer 1 (Topmost): Active Application Windows (Chrome, VSCode)
Layer 2: Desktop Icons (SHELLDLL_DefView)
Layer 3 (Target): WorkerW → [HWND AuraDesk C++ App]
Layer 4 (Bottom): Original Windows Wallpaper
```

### 1.2 Integration Flow
1. Find `Progman` handle via `FindWindowW(L"Progman", nullptr)`
2. Send message `0x052C` via `SendMessageTimeoutW` to separate worker windows
3. Enumerate windows (`EnumWindows`) to find `WorkerW` behind `SHELLDLL_DefView`
4. Call `SetParent(hWndApp, hWndWorkerW)` with window styles `WS_CHILD | WS_VISIBLE | WS_POPUP`

### 1.3 Input Forwarding
Since `SHELLDLL_DefView` sits above `WorkerW`, the app uses low-level hooks:
- `WH_MOUSE_LL` for mouse event forwarding
- `WH_KEYBOARD_LL` for keyboard event forwarding
- Hit-testing determines if click targets dashboard widgets vs desktop icons

## 2. Event-Driven Render Loop
Unlike traditional game loops (60-144 FPS), AuraDesk uses:

```
[Start Loop]
  ▼
Check: Any fullscreen/maximized app? → Sleep 1000ms if yes
  ▼
MsgWaitForMultipleObjects() with 1000ms timeout (second tick update)
  ▼
Branch based on events:
  - Mouse/Keyboard input → Render 1 frame UI + save state if changed
  - Pomodoro running → Update countdown & render 1 frame
  - 1-second timeout → Update digital clock & render 1 frame
```

### 2.1 Performance Guarantees
- CPU Idle: `< 0.5%`
- CPU Active: `< 3%`
- RAM: `< 35 MB`

## 3. Technology Stack

| Component | Technology | Reason |
|-----------|-----------|--------|
| OS Integration | Win32 API (`user32.dll`, `shell32.dll`, `dwmapi.dll`) | Direct access to Progman & WorkerW |
| Graphics | DirectX 11 (`d3d11.dll`, `dxgi.dll`) | Hardware acceleration, low memory |
| UI Framework | Dear ImGui (Custom Styling) | Immediate-mode GUI, low DOM overhead |
| Networking | WinHTTP (`winhttp.dll`) | Built-in Windows, no heavy dependencies |
| Data Persistence | `nlohmann/json` (single-header) | Instant JSON read/write |
| Fonts & Icons | `stb_truetype` + Inter/Plus Jakarta Sans + Lucide/Fastene | Modern typography, sharp vector icons |