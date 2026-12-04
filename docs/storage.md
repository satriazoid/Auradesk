# AuraDesk Data Storage Documentation

## 1. Storage Location
All data is saved automatically (*debounced save* 2 seconds after changes) to:
`%APPDATA%\AuraDesk\auradesk_data.json`

## 2. Data Schema Structure

### 2.1 Settings
```json
{
  "theme": "light",           // "light" | "dark"
  "privacy_mode": false,      // Boolean toggle for blur/hide mode
  "city": "Medan",            // Default weather city (configurable)
  "latitude": 3.5952,         // Geo coordinates for weather
  "longitude": 98.6722,       // Geo coordinates for weather
  "active_workspace_id": "ws_data"  // Currently selected workspace ID
}
```

### 2.2 Workspaces
```json
[
  { "id": "ws_kantor", "name": "Kerjaan Kantor", "icon": "building" },
  { "id": "ws_data", "name": "Data Analyst", "icon": "chart" },
  { "id": "ws_kuliah", "name": "Kuliah", "icon": "graduation" }
]
```

### 2.3 Tasks
```json
{
  "id": "t_01",
  "workspace_id": "ws_data",
  "title": "Chat DSI terkait tabungan emas",
  "completed": true,
  "created_at": "2026-12-03"
}
```

### 2.4 Schedules
```json
{
  "id": "sch_01",
  "category": "Hari kerja",
  "start_time": "08:00",
  "end_time": "12:00",
  "title": "Kerja di Kantor (PNS)",
  "icon": "briefcase"
}
```

### 2.5 Projects
```json
{
  "id": "prj_01",
  "workspace_id": "ws_data",
  "title": "Analisis Data Tugas Kuliah",
  "status": "in_progress",
  "progress": 45
}
```

### 2.6 Habits
```json
{
  "id": "hb_01",
  "title": "Belajar (>= 1 jam)",
  "completed_dates": ["2026-12-01", "2026-12-02"]
}
```

### 2.7 Sticky Notes
```json
{ "id": "sn_01", "content": "Resume DKO", "color": "#F3E8A6" }
```

### 2.8 Quick Launch
```json
{ "name": "VS Code", "path": "C:\\Users\\User\\AppData\\Local\\Programs\\Microsoft VS Code\\Code.exe" }
```

### 2.9 Learning Logs (Timestamp → Hours)
```json
{
  "2026-12-03": 120
}
```

## 3. Save Behavior
- Automatic debounced save: 2-second delay after last change
- All JSON persists to `%APPDATA%\AuraDesk\auradesk_data.json`
- Manual backup/restore via Settings modal