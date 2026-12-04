# Product Requirements Document (PRD)
**Nama Proyek:** AuraDesk — Native C++ Interactive Desktop Wallpaper Engine & Productivity Hub  
**Versi Dokumen:** 1.0.0  
**Target Platform:** Windows 10 (Build 1903+) & Windows 11 (x64)  
**Target Performa:** CPU Idle `< 0.5%` | CPU Active `< 3%` | RAM `< 35 MB`  

---

## 1. Ringkasan Eksekutif & Tujuan Produk
### 1.1 Latar Belakang
Aplikasi wallpaper interaktif komersial maupun *open-source* berbasis *web-wrapper* (seperti Chromium/CEF/WebView2) umumnya memakan beban CPU tinggi (`40%–70%` saat idle dan `>100%` spike) serta konsumsi RAM besar (`150 MB–500 MB`) akibat *render loop* 60 FPS yang berjalan terus-menerus.

### 1.2 Solusi & Tujuan
Membangun aplikasi wallpaper interaktif **100% Native C++** yang menyematkan antarmuka produktivitas (*all-in-one dashboard*) langsung ke lapisan *Desktop Wallpaper* Windows (`WorkerW`). Aplikasi dirancang dengan arsitektur **Event-Driven Rendering** sehingga layar hanya di-render ulang ketika terjadi interaksi pengguna (klik/ketik) atau perubahan waktu (1 detik sekali), menjaga efisiensi daya dan performa komputer tetap maksimal saat menjalankan aplikasi berat.

---

## 2. Arsitektur Teknologi & Stack Pemrograman

### 2.1 Bahasa Pemrograman & Compiler
* **Bahasa Utama:** C++20 (`ISO/IEC 14882:2020`)
* **Compiler:** MSVC (Visual Studio 2022) atau Clang-cl dengan optimasi `/O2` (Maximize Speed) & `/GL` (Whole Program Optimization).
* **Build System:** CMake (minimal versi 3.20) dengan `vcpkg` untuk manajemen dependensi.

### 2.2 Core Libraries & API
| Komponen | Teknologi / Library | Alasan Pemilihan |
| :--- | :--- | :--- |
| **OS Integration & Windowing** | Win32 API (`user32.dll`, `shell32.dll`, `dwmapi.dll`) | Akses langsung ke `Progman` & `WorkerW` untuk menempelkan *window* ke lapisan wallpaper tanpa overhead framework. |
| **Graphics API** | DirectX 11 (`d3d11.dll`, `dxgi.dll`) | Akselerasi perangkat keras (*hardware acceleration*) bawaan Windows dengan penggunaan memori sangat rendah. |
| **UI Framework** | **Dear ImGui** (Custom Styling + `ImGui::GetIO()`) | *Immediate-mode GUI* yang sangat cepat, mendukung *custom drawing* (grafik busur, *heatmap*, kalender) dan *input text* tanpa *DOM overhead*. |
| **Networking (Cuaca)** | WinHTTP (`winhttp.dll`) | Library bawaan Windows untuk melakukan *HTTP GET request* asinkron ke API cuaca (Open-Meteo / OpenWeatherMap) tanpa perlu *bundle* OpenSSL/cURL yang berat. |
| **Data Persistence** | `nlohmann/json` (Single-header C++) | Serialisasi dan deserialisasi data tugas, jadwal, kebiasaan, dan catatan ke file lokal `.json` secara instan. |
| **Font & Ikon** | `stb_truetype` (bawaan ImGui) + **Inter / Plus Jakarta Sans** + **Lucide / FontAwesome Icons** | Merender tipografi modern dan ikon vektor tajam pada berbagai skala DPI layar. |

---

## 3. Skema Sistem & Arsitektur Teknis

### 3.1 Skema Integrasi Lapisan Desktop Windows (`WorkerW` Injection)
```text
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
**Alur Injeksi Win32:**
1. Cari handle `Progman` via `FindWindowW(L"Progman", nullptr)`.
2. Kirim pesan `0x052C` via `SendMessageTimeoutW` untuk memisahkan *worker window*.
3. Enumerasi jendela (`EnumWindows`) untuk menemukan `WorkerW` yang berada tepat di belakang `SHELLDLL_DefView`.
4. Panggil `SetParent(hWndApp, hWndWorkerW)` dan atur gaya jendela menjadi `WS_CHILD | WS_VISIBLE` tanpa *border* (`WS_POPUP`).

### 3.2 Skema Interaktivitas (Mouse & Keyboard Forwarding)
Karena `SHELLDLL_DefView` (lapisan ikon desktop) berada di atas `WorkerW`, klik mouse secara default ditangkap oleh desktop:
1. Aplikasi memasang *Low-Level Mouse Hook* (`WH_MOUSE_LL`) dan *Keyboard Hook* (`WH_KEYBOARD_LL`) yang ringan.
2. Saat pengguna mengklik kiri (`WM_LBUTTONDOWN`) pada area desktop:
   * Sistem mengecek apakah jendela di bawah kursor adalah `SHELLDLL_DefView` atau `SysListView32` (desktop kosong, bukan ikon).
   * Jika kursor berada di atas widget dashboard (dan tidak menabrak ikon desktop), hook meneruskan koordinat klik `(x, y)` serta fokus input keyboard langsung ke `hWndApp` melalui `PostMessageW`.

### 3.3 Skema Optimasi Daya (*Event-Driven Render Loop*)
Berbeda dengan *game loop* standar yang merender 60–144 frame per detik terus-menerus:
```text
[Mulai Loop]
     │
     ▼
Apakah ada aplikasi lain Fullscreen / Maximized? ──(Ya)──► Tidur (Sleep 1000ms) [CPU = 0.0%]
     │ (Tidak)
     ▼
Tunggu Event via MsgWaitForMultipleObjects() (Timeout = 1000ms untuk update detik jam)
     │
     ├──► Ada Input Mouse / Keyboard? ──► Render 1 Frame UI + Simpan State jika berubah
     ├──► Pomodoro Timer Sedang Berjalan? ──► Update Countdown & Render 1 Frame
     └──► Timeout 1 Detik Tercapai? ──► Update Teks Jam Digital & Render 1 Frame
```

---

## 4. Spesifikasi Fitur & Modul UI (Sesuai Desain Referensi)

Tata letak menggunakan sistem **Responsive CSS-like Grid (12 Kolom × 4 Baris)** yang menyesuaikan resolusi monitor secara otomatis (`1920x1080`, `2560x1440`, dst.) dengan tema warna *Warm Cream / Sage Green / Earthy Pastel*.

### 4.1 Sidebar Navigasi Kiri (Vertical Dock)
* **Mode Fokus:** Menampilkan tampilan utama dashboard secara penuh.
* **Mode Malam (Dark Theme Toggle):** Mengubah palet warna kartu dari *Warm Cream* menjadi *Dark Slate/Charcoal* agar nyaman di malam hari.
* **Review:** Membuka modal ringkasan evaluasi mingguan.
* **Statistik:** Menampilkan grafik analitik produktivitas mendalam.
* **Setelan:** Pengaturan lokasi cuaca, jalur aplikasi *Quick Launch*, *auto-start Windows*, dan *Backup/Restore JSON*.
* **Privasi (Blur/Hide Mode):** Satu klik untuk menyamarkan teks sensitif (tugas, catatan, target) saat sedang *screen-sharing* atau presentasi.

### 4.2 Baris 1 (Header & Konteks Utama)
1. **Widget Jam & Sapaan (Kiri Atas - Hijau Sage):**
   * Menampilkan Hari, Tanggal lengkap (contoh: `Kamis, 3 Desember 2026`), Jam digital besar `HH:MM:ss`, serta sapaan dinamis (`Selamat Pagi`, `Selamat Siang`, `Selamat Sore`, `Selamat Malam`).
2. **Widget Cuaca Lokal (Biru Pastel):**
   * Mengambil data real-time via WinHTTP (interval update 30 menit): Nama Kota (misal: `Medan` / dapat diubah), Suhu (`30°C`), Kondisi (`Cerah berawan` + ikon vektor), Kelembapan (`76%`), Angin (`4 km/jam`), dan waktu pembaruan terakhir.
3. **Workspace Switcher (Tengah Atas):**
   * Kartu pilihan konteks kerja (misal: `Kerjaan Kantor`, `Data Analyst`, `Kuliah`) + tombol `+ Kelola Workspace`.
   * **Fungsi Inti:** Mengklik salah satu *Workspace* akan memfilter/mengganti isi daftar *Fokus Hari Ini*, *Jadwal*, dan *Project Command Center* sesuai konteks yang dipilih.
4. **Daily Briefing (Kanan Atas - Kuning Pastel):**
   * Ringkasan otomatis yang di-generate oleh sistem berdasarkan data widget lain:
     * Prioritas utama (tugas teratas yang belum selesai).
     * Jumlah *deadline* minggu ini.
     * Rekomendasi sesi belajar berikutnya.
     * Daftar kebiasaan (*habit*) hari ini yang belum dicentang.

### 4.3 Baris 2 (Eksekusi Harian & Manajemen Waktu)
5. **Fokus Hari Ini (To-Do List):**
   * Counter progres di pojok kanan atas (`1/4`).
   * Daftar tugas dengan *checkbox* interaktif (mencoret teks saat selesai), tombol hapus saat *hover*, dan input `+ Tambah tugas...` di bagian bawah.
6. **Pomodoro Timer:**
   * Preset mode: `Fokus 25'`, `Break 5'`, `Long 15'`, `Deep 50'`.
   * *Circular Progress Ring* di tengah dengan pilihan tag kategori (`Data`, `Kerja`, `Skripsi`).
   * Kontrol: *Reset*, *Play/Pause*, *Skip*, serta statistik harian (`Sesi hari ini`, `Total fokus`, `Streak`).
   * Memicu notifikasi suara ringan (`PlaySoundW`) saat waktu habis.
7. **Jadwal Hari Ini (Time-Blocking):**
   * Dropdown filter kategori jadwal (`Hari kerja`, `Akhir pekan`, `Kuliah`).
   * Daftar blok waktu (`08:00 - 12:00 Kerja di Kantor`, dll.) dengan indikator titik oranye pada jadwal yang sedang aktif saat ini.
   * Footer dinamis menghitung mundur jadwal berikutnya (contoh: `Berikutnya: Istirahat & makan siang (32 mnt)`).
8. **Project Command Center (Kanban Board):**
   * Tombol `+ Project` untuk menambah kartu proyek baru.
   * 3 Kolom status: `Backlog`, `In Progress`, dan `Completed` dengan penghitung jumlah item.
   * Kartu proyek mendukung *drag-and-drop* antar kolom serta *progress bar* persentase (`0% - 100%`).
9. **Kalender Bulanan & Agenda:**
   * Navigasi bulan (`< DESEMBER 2026 >`), penanda tanggal hari ini, indikator titik warna pada tanggal yang memiliki agenda, serta panel `Agenda [Tanggal]` di bagian bawah.

### 4.4 Baris 3 (Target Jangka Panjang & Kebiasaan)
10. **Roadmap & Skill Progress (Contoh: Data Analyst Roadmap):**
    * Daftar *skill* (`Excel`, `SQL`, `Python`, `Power BI`, `English`) dengan *horizontal progress bar* warna-warni yang dapat disesuaikan persentasenya.
    * Indikator `Target mingguan` vs `Realisasi` jam belajar.
11. **My Goals 2026-2027:**
    * Tombol `+ Goal` untuk menambah target besar beserta bulan/tahun target (`Target: Jun 2027`) dan indikator *progress bar* mini.
12. **Kebiasaan Baik (Weekly Habit Tracker):**
    * Matriks 7 hari (`Sen` s/d `Min`) dengan tombol lingkaran *check-in* untuk setiap kebiasaan (`Belajar >= 1 jam`, `Olahraga`, `Minum air`, `Baca`, `Duolingo`).
    * *Circular gauge* persentase kepatuhan mingguan dan penghitung `Streak`.
13. **Produktivitas Hari Ini (Summary Gauge):**
    * *Semi-circular gauge* (`0% Target harian`) yang dihitung otomatis dari gabungan: *Tugas selesai*, *Waktu fokus*, *Waktu belajar*, dan *Habit selesai*.

### 4.5 Baris 4 (Riwayat, Catatan & Utilitas Cepat)
14. **Learning Activity (6 Bulan Terakhir):**
    * *Contribution Heatmap* bergaya GitHub (grid kotak 26 minggu × 7 hari) yang otomatis terisi saat pengguna menyelesaikan sesi *Pomodoro* belajar, lengkap dengan `Total belajar`, `Current streak`, dan `Best streak`.
15. **Catatan Cepat (Sticky Notes):**
    * Papan catatan tempel berwarna kuning pastel dengan pin hijau. Pengguna dapat langsung mengklik untuk mengetik catatan bebas atau menekan `+` untuk menambah *sticky note* baru.
16. **Quick Launch:**
    * Grid ikon pintasan aplikasi/folder lokal (Explorer, Excel, VS Code, Chrome, Notion, dll.).
    * Mengeksekusi perintah *native* `ShellExecuteW(NULL, L"open", path, ...)` secara instan tanpa membuka *command prompt*.
    * Tombol `Jurnal` untuk membuka modal penulisan jurnal harian.
17. **Daily Quote Card (Kanan Bawah):**
    * Menampilkan kutipan motivasi/ayat harian yang dapat dikustomisasi atau diacak dari daftar kutipan lokal.

---

## 5. Skema Penyimpanan Data Lokal (`auradesk_data.json`)

Semua perubahan disimpan secara otomatis (*debounced save* setiap 2 detik setelah ada perubahan) ke `%APPDATA%\AuraDesk\auradesk_data.json`:

```json
{
  "settings": {
    "theme": "light",
    "privacy_mode": false,
    "city": "Medan",
    "latitude": 3.5952,
    "longitude": 98.6722,
    "active_workspace_id": "ws_data"
  },
  "workspaces": [
    { "id": "ws_kantor", "name": "Kerjaan Kantor", "icon": "building" },
    { "id": "ws_data", "name": "Data Analyst", "icon": "chart" },
    { "id": "ws_kuliah", "name": "Kuliah", "icon": "graduation" }
  ],
  "tasks": [
    {
      "id": "t_01",
      "workspace_id": "ws_data",
      "title": "Chat DSI terkait tabungan emas",
      "completed": true,
      "created_at": "2026-12-03"
    }
  ],
  "schedules": [
    {
      "id": "sch_01",
      "category": "Hari kerja",
      "start_time": "08:00",
      "end_time": "12:00",
      "title": "Kerja di Kantor (PNS)",
      "icon": "briefcase"
    }
  ],
  "projects": [
    {
      "id": "prj_01",
      "workspace_id": "ws_data",
      "title": "Analisis Data Tugas Kuliah",
      "status": "in_progress",
      "progress": 45
    }
  ],
  "habits": [
    {
      "id": "hb_01",
      "title": "Belajar (>= 1 jam)",
      "completed_dates": ["2026-12-01", "2026-12-02"]
    }
  ],
  "sticky_notes": [
    { "id": "sn_01", "content": "Resume DKO", "color": "#F3E8A6" }
  ],
  "quick_launch": [
    { "name": "VS Code", "path": "C:\\Users\\User\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe" }
  ],
  "learning_logs": {
    "2026-12-03": 120
  }
}
```

---

## 6. Rencana Pengembangan Bertahap (Phased Roadmap)

Pengembangan dipecah menjadi **5 Fase Terstruktur** agar aplikasi dapat diuji stabilitas dan penggunaan memorinya di setiap tahap:

### Fase 1: Fondasi Win32, `WorkerW` Injection & DirectX 11 Loop (Minggu 1)
* **Target:** Membuat aplikasi C++ kosong yang berhasil menempel di bawah ikon desktop Windows 10/11 tanpa menutupi *Taskbar* maupun *Desktop Icons*.
* **Deliverables:**
  * Implementasi fungsi `AttachToDesktopWorkerW()`.
  * Inisialisasi *DirectX 11 Device & SwapChain*.
  * Implementasi *Event-Driven Loop* (`MsgWaitForMultipleObjects`) + deteksi *fullscreen window* (`GetForegroundWindow`) untuk auto-pause.
  * **Kriteria Lolos:** CPU usage saat idle terbukti `0.0% - 0.3%` di Task Manager.

### Fase 2: Input Hook Interaktif & Sistem Grid UI Dasar (Minggu 2)
* **Target:** Memastikan klik mouse dan ketikan keyboard dapat menembus lapisan `SHELLDLL_DefView` menuju aplikasi C++ tanpa mengganggu fungsi klik pada ikon desktop.
* **Deliverables:**
  * Implementasi `WH_MOUSE_LL` & `WH_KEYBOARD_LL` dengan *hit-testing* area ikon desktop.
  * Integrasi **Dear ImGui** + pemuatan font (`Plus Jakarta Sans`) dan ikon.
  * Pembuatan layout 12-kolom dengan kartu *rounded corners* sesuai palet warna pada desain.

### Fase 3: Implementasi Modul Produktivitas Inti & Penyimpanan JSON (Minggu 3–4)
* **Target:** Membangun seluruh widget interaktif dan menghubungkannya ke penyimpanan lokal `nlohmann/json`.
* **Deliverables:**
  * Modul Jam Digital, *Workspace Switcher*, *Fokus Hari Ini* (CRUD To-Do), *Jadwal Hari Ini* (dengan deteksi waktu aktif), dan *Catatan Cepat* (editable text).
  * Modul *Pomodoro Timer* dengan *custom ImGui DrawList* untuk lingkaran progres dan notifikasi audio.
  * Modul *Kanban Board* (`Backlog`, `In Progress`, `Completed`) dengan fitur *drag-and-drop*.

### Fase 4: Analitik Visual, Kalender & Integrasi API Cuaca (Minggu 5)
* **Target:** Menyelesaikan widget berbasis visualisasi data dan koneksi jaringan asinkron.
* **Deliverables:**
  * *Custom Drawing* untuk *Learning Activity Heatmap* (6 bulan), *Kebiasaan Baik* (7-day tracker), *Roadmap Progress Bars*, dan *Semi-circular Gauge* Produktivitas.
  * Modul Kalender dinamis (perhitungan tahun kabisat, hari dalam bulan, dan agenda harian).
  * Thread terpisah menggunakan `WinHTTP` untuk mengambil data cuaca kota secara berkala tanpa memblokir *UI thread*.
  * Integrasi `ShellExecuteW` untuk tombol *Quick Launch*.

### Fase 5: Optimasi Memori, Fitur Tambahan & Packaging Rilis (Minggu 6)
* **Target:** Memastikan aplikasi stabil dijalankan 24/7, mendukung multi-monitor, dan mudah didistribusikan.
* **Deliverables:**
  * Fitur *Sidebar* lengkap (*Mode Malam*, *Mode Privasi/Blur*, *Modal Setelan*, *Export/Import Backup JSON*).
  * Penanganan perubahan resolusi layar (`WM_DISPLAYCHANGE`) dan dukungan multi-monitor.
  * Penambahan opsi *Start with Windows* via Registry (`HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`).
  * Kompilasi rilis statis (`/MT`) sehingga menghasilkan satu file `AuraDesk.exe` mandiri (`< 3 MB`) tanpa perlu instalasi *runtime* tambahan.

---

## 7. Struktur Direktori Proyek C++
```text
AuraDesk/
├── CMakeLists.txt
├── vcpkg.json
├── assets/
│   ├── fonts/
│   │   ├── PlusJakartaSans-Regular.ttf
│   │   ├── PlusJakartaSans-Bold.ttf
│   │   └── lucide-icons.ttf
│   └── sounds/
│       └── timer_done.wav
├── src/
│   ├── main.cpp                  # Entry point & Event-driven loop
│   ├── core/
│   │   ├── DesktopEmbedder.hpp   # Logika Progman & WorkerW Win32
│   │   ├── InputHook.hpp         # Low-level mouse & keyboard forwarding
│   │   ├── DX11Renderer.hpp      # Manajemen DirectX 11 & ImGui context
│   │   └── StorageManager.hpp    # Load/Save JSON & Auto-backup
│   ├── services/
│   │   ├── WeatherService.hpp    # WinHTTP async weather fetcher
│   │   └── AppLauncher.hpp       # Wrapper ShellExecuteW untuk Quick Launch
│   └── ui/
│       ├── Theme.hpp             # Palet warna Light/Dark & styling ImGui
│       ├── MainDashboard.hpp     # Grid layout utama & Sidebar
│       └── widgets/              # Komponen modular per kartu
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
└── README.md
```