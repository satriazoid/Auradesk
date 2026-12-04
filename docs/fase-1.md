# Fase 1 — Fondasi Win32, WorkerW Injection & DX11

Fitur yang dibuat:
- **WorkerW injection** — tempel window di bawah ikon desktop, tanpa nutupi Taskbar
- **DirectX 11** — inisialisasi device + swapchain
- **Event-driven loop** — render hanya saat interaksi, CPU idle < 0.3%
- **Fullscreen detection** — auto-pause saat app lain fullscreen

Kriteria lolos: CPU idle `0.0–0.3%`, RAM < 35 MB.
