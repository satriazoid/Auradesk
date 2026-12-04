# AuraDesk Feature Documentation

## 4.1 Sidebar Navigation (Vertical Dock)

| Feature | Description |
|---------|-------------|
| **Mode Fokus** | Full dashboard display |
| **Dark Theme Toggle** | Color palette shift from Warm Cream to Dark Slate/Charcoal |
| **Review** | Weekly evaluation summary modal |
| **Statistics** | Deep productivity analytics graph |
| **Settings** | Weather location, Quick Launch paths, auto-start Windows, JSON Backup/Restore |
| **Privacy/Blur Mode** | One-click text masking during screen-sharing/presentations |

## 4.2 Header Row (Row 1)

### 4.2.1 Clock & Greeting (Top-Left - Sage Green)
- Day/Full date (e.g., `Kamis, 3 Desember 2026`)
- Large digital clock `HH:MM:ss`
- Dynamic greeting (`Selamat Pagi`, `Selamat Siang`, `Selamat Sore`, `Selamat Malam`)

### 4.2.2 Local Weather (Top-Right - Pastel Blue)
- Real-time data via WinHTTP (30-minute update interval)
- City name (default: `Medan`, configurable)
- Temperature (`30°C`), weather condition (`Cerah berawan` + vector icon)
- Humidity (`76%`), wind (`4 km/jam`)
- Last update timestamp

### 4.2.3 Workspace Switcher (Top-Center)
- Workspace cards (`Kerjaan Kantor`, `Data Analyst`, `Kuliah`)
- `+ Manage Workspace` button
- Clicking a workspace filters/switches: Today's Focus, Schedule, Project Command Center

### 4.2.4 Daily Briefing (Top-Right - Pastel Yellow)
- Auto-generated summary based on other widget data:
  - Main pending task
  - This week's deadline count
  - Next recommended study session
  - Today's unchecked habits

## 4.3 Execution Row (Row 2)

### 4.3.1 Today's Focus (To-Do List)
- Progress counter top-right (`1/4`)
- Interactive checkbox items (strikethrough on complete)
- Delete button on hover
- `+ Add new task...` input at bottom

### 4.3.2 Pomodoro Timer
- Presets: `Focus 25'`, `Break 5'`, `Long 15'`, `Deep 50'`
- Circular progress ring with category tags (`Data`, `Kerja`, `Skripsi`)
- Controls: `Reset`, `Play/Pause`, `Skip`
- Daily stats: `Today's sessions`, `Total focus`, `Streak`
- Light sound notification (`PlaySoundW`) when time expires

### 4.3.3 Today's Schedule (Time-Blocking)
- Category filter: `Hari kerja`, `Akhir pekan`, `Kuliah`
- Time block list with orange indicator for active block
- Dynamic footer: `Berikutnya: Istirahat & makan siang (32 mnt)`

### 4.3.4 Project Command Center (Kanban Board)
- `+ Project` button for new project cards
- 3 status columns: `Backlog`, `In Progress`, `Completed`
- Item counters per column
- Drag-and-drop between columns
- Progress bar per project (`0% - 100%`)

### 4.3.5 Monthly Calendar & Agenda
- Month navigation (`< DESEMBER 2026 >`)
- Today indicator, colored dots for dates with agenda
- Bottom agenda panel for selected date

## 4.4 Extended Row (Row 3)

### 4.4.1 Roadmap & Skill Progress
- Skill list: `Excel`, `SQL`, `Python`, `Power BI`, `English`
- Horizontal color-coded progress bars (adjustable percentage)
- Weekly target vs realized study hours indicator

### 4.4.2 My Goals 2026-2027
- `+ Goal` button for major targets with month/year (`Target: Jun 2027`)
- Mini progress bar per goal

### 4.4.3 Weekly Habit Tracker
- 7-day matrix (`Sen` - `Min`)
- Circular check-in buttons per habit (`Belajar >= 1 jam`, `Olahraga`, `Minum air`, `Baca`, `Duolingo`)
- Weekly compliance gauge and `Streak` counter

### 4.4.4 Today's Productivity Gauge
- Semi-circular gauge (`0% daily target`)
- Auto-calculated from: completed tasks, focus time, study time, completed habits

## 4.5 Utility Row (Row 4)

### 4.5.1 Learning Activity (Last 6 Months)
- GitHub-style contribution heatmap (26 weeks × 7 days grid)
- Auto-filled on completed learning Pomodoro sessions
- `Total study`, `Current streak`, `Best streak`

### 4.5.2 Quick Notes (Sticky Notes)
- Color pastel yellow post-it with green pin
- Click to type free-form notes
- `+` button for new sticky notes

### 4.5.3 Quick Launch
- Grid of application/folder shortcuts (Explorer, Excel, VS Code, Chrome, Notion, etc.)
- Instant execution via `ShellExecuteW(NULL, L"open", path, ...)`

### 4.5.4 Daily Quote Card (Bottom-Right)
- Motivational quote/daily verse
- Customizable or random from local list