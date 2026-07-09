# Build Instructions — SysPulse

SysPulse is a C++17 / Qt6 (Widgets) application built with CMake. It has been
verified on **Windows** (MSVC/MinGW) and **Linux** (GCC, `/proc`-based
monitoring).

---

## 1. Prerequisites

| Tool | Minimum version | Notes |
|---|---|---|
| CMake | 3.16 | `winget install Kitware.CMake` (Windows) or your package manager on Linux |
| Qt6 | 6.x, Widgets + Core + Gui modules | Qt Online Installer, or `vcpkg install qt6-base`, or your distro's `qt6-base-dev` package |
| Compiler | MSVC (VS 2019+) or MinGW-w64 on Windows; GCC 9+ or Clang on Linux | Must match the Qt kit you installed |
| pthreads | Linux only | Usually preinstalled; CMake finds it via `find_package(Threads REQUIRED)` |

Windows-only libraries linked automatically by CMake: `pdh`, `psapi` (for
process/performance data via WinAPI).

---

## 2. Get the source

```bash
git clone <YOUR_GITHUB_REPO_URL>
cd SysPulse
```

(Or unzip the submitted archive and `cd` into the `SysPulse` folder.)

---

## 3. Build — Command Line (Windows PowerShell)

```powershell
cmake -B build -S .
cmake --build build --config Release
```

If CMake can't auto-locate Qt6, point it at your Qt install:

```powershell
cmake -B build -S . -DCMAKE_PREFIX_PATH="C:/Qt/6.7.0/msvc2019_64"
```

Run it:

```powershell
.\build\SysPulse.exe
# or, if your generator produces a config subfolder:
.\build\Release\SysPulse.exe
```

---

## 4. Build — Command Line (Linux)

```bash
cmake -B build -S .
cmake --build build -j$(nproc)
./build/SysPulse
```

If Qt6 isn't found, install the dev package (Debian/Ubuntu example):

```bash
sudo apt install qt6-base-dev cmake g++
```

---

## 5. Build — VS Code (Windows or Linux)

1. Install extensions **CMake Tools** and **C/C++** (both Microsoft).
2. Open the project folder: `code SysPulse`
3. `Ctrl+Shift+P` → **CMake: Select a Kit** → choose the kit matching your
   Qt6 install (e.g. "Visual Studio Community 2022 - amd64" or your MinGW
   64-bit kit).
4. If Qt6 isn't auto-detected, add to `.vscode/settings.json`:
   ```json
   {
     "cmake.configureArgs": [
       "-DCMAKE_PREFIX_PATH=C:/Qt/6.7.0/msvc2019_64"
     ]
   }
   ```
   (adjust the path to your actual Qt6 install location)
5. `Ctrl+Shift+P` → **CMake: Configure**, then **CMake: Build**.
6. Press the ▶ **Run** button in the CMake Tools status bar, or run the
   built executable directly as shown above.

---

## 6. First-run behavior

On first launch, SysPulse writes next to the executable:
- `config.json` — default monitoring interval, thresholds, and paths
- `logs/` — `performance_log.csv`, `alerts_log.csv`
- `reports/` — generated report exports (created on demand from the Logs & Reports tab)

All of these are also configurable live from the **Settings** tab without
restarting the app.

---

## 7. Distributing a built binary (Windows)

Qt apps need their DLLs alongside the `.exe` to run on a machine without Qt
installed:

```powershell
windeployqt build\SysPulse.exe
```

This copies the required Qt DLLs and the `platforms/` plugin folder next to
the executable. Without this step, the app may fail to launch with a
"missing Qt platform plugin" error on machines without a full Qt install.

---

## 8. Troubleshooting

| Symptom | Fix |
|---|---|
| `cmake` not recognized in terminal | Restart the terminal after installing CMake so PATH updates take effect, or call the full path directly (`C:\Program Files\CMake\bin\cmake.exe`) |
| `Could NOT find Qt6` | Pass `-DCMAKE_PREFIX_PATH=<path-to-Qt-kit>` pointing at the Qt6 install matching your compiler/architecture |
| App launches with no window / plugin errors | Run `windeployqt` on the `.exe`, or manually copy the Qt `platforms` folder next to it |
| `Could NOT find WrapVulkanHeaders` during configure | Harmless — SysPulse doesn't use Vulkan; this is a Qt6 internal optional feature check and can be ignored |