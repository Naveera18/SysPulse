# SysPulse — System Resource Monitor & Performance Analyzer
# Author Name - Naveera Farhan
## Description
A production-style C++17 / Qt6 desktop application that monitors CPU, memory,
disk and running processes in real time, logs performance history, generates
reports, and raises threshold-based alerts.

---

## Features

| Spec requirement | Where it's implemented |
|---|---|
| System information (OS, CPU, RAM, disk, host, uptime) | `SystemInfo` + Dashboard tab |
| CPU monitoring (usage, load, cores, history) | `CpuMonitor` + live graph on Dashboard |
| Memory monitoring (total/used/available/swap) | `MemoryMonitor` |
| Disk monitoring | `DiskMonitor` |
| Process manager (view/search/sort/terminate) | `ProcessManager` + Processes tab |
| Performance logging | `Logger` → `logs/performance_log.csv` |
| Report generation (Daily, Health, CPU/Memory summary, Resource Consumption; CSV/TXT) | `ReportGenerator` + Logs & Reports tab |
| Alert system with configurable thresholds | `AlertManager` + system tray notifications |
| Search & statistics, filter logs by date | Logs & Reports tab |
| Configuration management (interval, thresholds, paths) | `ConfigManager` (`config.json`) + Settings tab |
| Multithreaded monitoring | `MonitorWorker` runs on a dedicated `QThread` |
| Cross-platform compatibility | Every core monitor has a Windows (WinAPI) and Linux (`/proc`) implementation behind `#ifdef _WIN32` |
| Automatic log cleanup (bonus) | "Clean Up Old Logs" button, configurable retention days |
| GUI dashboard (bonus) | Full Qt6 Widgets application with custom-drawn usage graph (no extra chart library needed) |

## Architecture

```
src/
├── main.cpp                  Application entry point, dark theme, metatype registration
├── core/                     Platform logic — no GUI dependencies except Qt's JSON/threading
│   ├── SystemInfo.*          Static system facts (OS, CPU model, RAM, uptime...)
│   ├── CpuMonitor.*          Rolling CPU usage % + history buffer
│   ├── MemoryMonitor.*       RAM + swap snapshot
│   ├── DiskMonitor.*         Disk usage snapshot for a given path
│   ├── ProcessManager.*      Process enumeration, per-process CPU/mem, termination
│   ├── Logger.*              Thread-safe CSV performance + alert logging, log cleanup
│   ├── AlertManager.*        Threshold evaluation with debounced (edge-triggered) alerts
│   ├── ReportGenerator.*     Builds Daily/Health/CPU/Memory/Resource reports as CSV or TXT
│   ├── ConfigManager.*       Loads/saves config.json (Qt JSON classes)
│   └── MonitorWorker.*       QThread worker that ties all monitors together each tick
└── gui/                       Qt Widgets UI, one file per tab
    ├── MainWindow.*           Owns the worker thread + wires signals/slots
    ├── DashboardWidget.*      System info + live usage bars + CPU history graph
    ├── UsageGraphWidget.*     Custom QPainter line chart (no QtCharts dependency)
    ├── ProcessTableWidget.*   Searchable/sortable process table + terminate button
    ├── LogsReportsWidget.*    Log viewer, date filter, alert history, report generation
    └── SettingsWidget.*       Interval/threshold/path configuration form
```

**Why this design:** all system-programming logic (`core/`) is plain C++ with
zero GUI coupling, so it's independently testable and the platform-specific
code (`#ifdef _WIN32` vs. Linux `/proc`) is isolated to one `.cpp` file per
concern. The GUI (`gui/`) only talks to `core/` through small structs
(`ProcessInfo`, `PerformanceSample`, `AlertEvent`) and Qt signals/slots, so
monitoring never blocks the UI thread.

This project was actually compiled and run (Linux `/proc` code path) during
development to verify the logic before you build the Windows path in VS Code.

---

## Building in VS Code (Windows)

You already have Qt6 + CMake set up from CPP-2, so the steps are the same
stack — just a new project.

### 1. Prerequisites
- **Qt6** (Widgets, Core, Gui) — via the Qt Online Installer or `vcpkg install qt6-base`
- **CMake** ≥ 3.16 — `winget install Kitware.CMake`
- **A compiler**: MSVC (Visual Studio Build Tools) or MinGW-w64, whichever Qt6 kit you installed
- VS Code extensions: **CMake Tools** and **C/C++** (both from Microsoft)

### 2. Open the project
```powershell
cd D:\Naveera
# unzip SysPulse.zip here, then:
code SysPulse
```

### 3. Configure the CMake kit
- `Ctrl+Shift+P` → **CMake: Select a Kit** → pick the Qt-matching kit
  (e.g. "Visual Studio Community 2022 - amd64" or your MinGW 64-bit kit).
- If CMake can't find Qt6 automatically, add to `.vscode/settings.json`:
  ```json
  {
    "cmake.configureArgs": [
      "-DCMAKE_PREFIX_PATH=C:/Qt/6.7.0/msvc2019_64"
    ]
  }
  ```
  (adjust the path to wherever your Qt6 install actually is)

### 4. Build
- `Ctrl+Shift+P` → **CMake: Configure**, then **CMake: Build**
  (or press the Build button in the bottom status bar — no `make` needed,
  CMake Tools drives Ninja/MSBuild directly, same as your CPP-2 setup)

### 5. Run
- Press the ▶ **Run** button in the CMake Tools status bar, or run directly:
  ```powershell
  .\build\SysPulse.exe
  ```
- On first run it writes `config.json`, `logs/`, and `reports/` next to the executable.
- If it launches with no window decoration/plugin errors, copy the Qt `platforms`
  folder next to the .exe, or run `windeployqt build\SysPulse.exe` once to
  bundle all required Qt DLLs for distribution.

---

## Configuration (`config.json`)

```json
{
  "monitoring_interval_ms": 1500,
  "thresholds": { "cpu_percent": 85.0, "memory_percent": 85.0, "disk_percent": 90.0 },
  "log_file_path": "logs/performance_log.csv",
  "alert_log_path": "logs/alerts_log.csv",
  "report_export_dir": "reports",
  "cpu_history_length": 60,
  "log_cleanup_days": 14
}
```
All of these are also editable live from the **Settings** tab — changes are
applied to the running monitor thread immediately without a restart.

## Sample deliverables included

- `logs/sample_performance_log.csv`, `logs/sample_alerts_log.csv` — real output from a test run
- `reports/daily_report_*.txt`, `reports/system_health_report_*.txt`, `reports/resource_consumption_*.csv` — real generated reports

## Notes on process CPU% and Windows privileges

- Per-process CPU% is computed the same way Task Manager's "Details" tab does:
  diffing `GetProcessTimes` (Windows) / `/proc/[pid]/stat` (Linux) between ticks.
- Terminating some system/protected processes will fail with an access-denied
  style message — this is expected OS behavior, not a bug; the app surfaces
  the error via a message box rather than crashing.
