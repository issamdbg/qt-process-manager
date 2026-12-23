# ProcPilot — Qt 6 / C++17 Process Manager

[![CI](https://github.com/issamdbg/qt-process-manager/actions/workflows/ci.yml/badge.svg)](https://github.com/issamdbg/qt-process-manager/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599c?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6.2%2B-41cd52?logo=qt&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-1f6feb)
![License](https://img.shields.io/badge/license-MIT-green.svg)

> **ProcPilot** is a fast, native desktop process manager built with **Qt 6 Widgets** and **C++17**.
> Search live processes by **PID**, name, user, executable path, status or command line, inspect their details, control them, and export the filtered view — all in a clean dark interface.

![ProcPilot main window](docs/screenshot.png)

---

## Table of contents

- [Features](#features)
- [Search syntax](#search-syntax)
- [Screenshots](#screenshots)
- [Quick start](#quick-start)
- [Command-line options](#command-line-options)
- [How it works](#how-it-works)
- [Testing & CI](#testing--ci)
- [Project structure](#project-structure)
- [Platform notes](#platform-notes)
- [License](#license)

---

## Features

| Area | What you get |
|---|---|
| **Live process table** | PID, name, CPU %, memory (RSS), threads, status, user and executable path, refreshed every 1s / 2s / 5s or on demand (`F5`) |
| **Instant search** | Free-text terms match PID, name, user, path or status — plus field filters (`pid:`, `ppid:`, `name:`, `user:`, `path:`, `status:`, `cmd:`), wildcards and negations |
| **PID lookup** | Type a PID (or `pid:6210`) to jump straight to one process; `pid:62*` matches a PID prefix |
| **Scope & status filters** | All / User / System processes and Any / Running / Sleeping / Suspended / Zombie / Idle / Unknown |
| **Sortable columns** | Click any header — CPU is the default descending sort, memory, PID, name, threads, status, user and path are all sortable |
| **Details pane** | Overview, resources (CPU time, RSS, virtual memory, disk I/O) and identity (full executable path + command line, selectable text) |
| **Process control** | Terminate, suspend and resume with confirmation dialogs; system processes get an extra warning, zombies and self are guarded |
| **Export** | Save the *filtered* view as CSV or JSON (menu or toolbar) |
| **Summary header** | Aggregate CPU, memory usage, process count and uptime in live stat chips |
| **Context menu** | Right-click a row for suspend / resume / terminate / copy details / copy PID |
| **Platform backends** | Windows (Toolhelp32 + `NtSuspendProcess` / `NtResumeProcess` / `TerminateProcess`) and Linux (`/proc` + POSIX signals) |
| **Demo mode** | `--demo` uses a realistic 59-process synthetic dataset — safe for screenshots, demos and testing |
| **Automation friendly** | `--query`, `--scope`, `--status`, `--sort`, `--select-pid` and `--screenshot <path>` (headless PNG capture) |
| **Zero heavy dependencies** | Pure Qt 6 Widgets + the C++ standard library; no KDE Frameworks, no third-party libraries |

---

## Search syntax

Terms are **case-insensitive**, **AND-joined**, and can use `*` wildcards. Prefix a term with `-` to exclude matches.

| Example | Matches |
|---|---|
| `6210` | Free text: any PID, name, user, path or status containing `6210` |
| `pid:6210` | Exact PID |
| `pid:62*` | Process whose PID starts with `62` |
| `ppid:4242` | Process whose parent PID is `4242` |
| `name:chrome*` | Process name starting with `chrome` |
| `user:Admin` | Owning user contains `Admin` |
| `path:system32` | Executable path contains `system32` |
| `status:suspended` | Status: `running`, `sleeping`, `suspended`, `zombie`, `idle`, `unknown` |
| `cmd:--port` | Command line contains `--port` |
| `name:chrome* user:Admin status:running` | Combined filters (AND) |
| `-name:svchost` | Everything **except** `svchost` processes |

The **Scope** and **Status** dropdowns combine with the search box, and the status bar always shows how many processes are visible out of the total.

---

## Screenshots

| PID search | Full view |
|---|---|
| ![Search by PID](docs/screenshot-search.png) | ![All processes](docs/screenshot.png) |

---

## Quick start

### Requirements

- **Qt 6.2+** (Widgets module; developed against Qt 6.12)
- **CMake 3.21+** and a **C++17** compiler
- Windows: MSVC 2022 or MinGW-w64 (the Windows backend links `psapi`)
- Linux: a C++17 compiler (`g++`) and `qt6-base-dev` (plus `ninja-build` or `make`)

### Build on Windows (MSVC or MinGW)

```powershell
# From a Qt command prompt (or after adding Qt's bin + compiler to PATH)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64
cmake --build build
.\build\procpilot.exe
```

With MinGW, also pass `-DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1510_64/bin/g++.exe` and keep `C:\Qt\6.12.1\mingw_64\bin` and `C:\Qt\Tools\mingw1510_64\bin` on `PATH` so the Qt DLLs are found at runtime.

### Build on Linux

```bash
sudo apt-get install -y build-essential cmake ninja-build qt6-base-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/procpilot
```

### Try it safely in demo mode

```bash
procpilot --demo                      # synthetic dataset, no real processes touched
procpilot --demo --query "pid:6256"
procpilot --demo --status suspended
```

> On real processes, `ProcPilot` may need elevated rights (Administrator on Windows, root on Linux) to inspect or control processes owned by other users. Actions that fail because of permissions show a clear error instead of crashing.

---

## Command-line options

| Option | Description |
|---|---|
| `--demo` | Use the built-in synthetic dataset instead of real processes |
| `--query <query>` | Initial search query, e.g. `"pid:6210"` or `"name:chrome* user:Admin"` |
| `--scope <all\|user\|system>` | Initial scope filter |
| `--status <any\|running\|sleeping\|suspended\|zombie\|idle\|unknown>` | Initial status filter |
| `--sort <column>:<asc\|desc>` | Initial sort (`pid`, `name`, `cpu`, `memory`, `threads`, `status`, `user`, `path`) |
| `--select-pid <pid>` | Select (and scroll to) the row with this PID after startup |
| `--screenshot <path>` | Render the window to a PNG and exit (implies `--demo` unless `--real` is given) |
| `--offscreen` | Use the offscreen platform plugin (headless rendering) |
| `--real` | With `--screenshot`, capture real processes instead of the demo dataset |
| `--help`, `--version` | Standard Qt command-line help/version |

Example — a headless 2x screenshot of the demo dataset with PID 6210 selected:

```bash
QT_SCALE_FACTOR=2 procpilot --screenshot docs/screenshot.png --demo --select-pid 6210 --offscreen
```

---

## How it works

```mermaid
flowchart LR
    subgraph Backends
        W["ProcessBackendWindows<br/>Toolhelp32 · GetProcessTimes · NtSuspendProcess"]
        L["ProcessBackendLinux<br/>/proc/[pid]/* · kill(SIGSTOP/SIGCONT/SIGKILL)"]
        D["ProcessBackendDemo<br/>59 synthetic processes"]
    end

    B["ProcessSampler<br/>computes CPU % deltas between samples"] --> M["ProcessTableModel<br/>QAbstractTableModel + roles"]
    W --> B
    L --> B
    D --> B
    M --> P["ProcessFilterProxyModel<br/>search terms · scope · status · sorting"]
    P --> T["QTableView + UsageBarDelegate"]
    P --> X["Exporter<br/>CSV / JSON"]
    T --> MW["MainWindow<br/>header · search bar · details pane · menus"]
    MW --> C["Process control<br/>terminate · suspend · resume"]
    C --> W
    C --> L
    C --> D
```

### Design highlights

- **Clean separation:** `procpilot_core` is a static library (backends, sampler, model, proxy, exporter, formatting) with **no UI dependency** — the same library is linked by the GUI and by the unit-test executable.
- **CPU % is derived, not guessed:** `ProcessSampler` stores the previous sample's CPU seconds per PID and divides the delta by elapsed wall time × logical CPU count. First samples report `0.0 %`; PID reuse (CPU time going backwards) is handled.
- **Typed Qt roles:** the table model exposes `PidRole`, `NameRole`, `CpuRole`, `MemoryRole`, `StatusRole`, `UserRole`, `SystemRole`, etc., so the proxy sorts numerically (CPU, memory, PID) while the view displays formatted text (`288.9 MB`, `6.5 %`).
- **Testable filter engine:** `ProcessFilterProxyModel::matches(info, query, scope)` is a pure function — the unit tests exercise 30+ query/scope combinations without creating a window.
- **Backends are swappable:** `ProcessBackend::createReal()` selects Toolhelp32 on Windows and `/proc` on Linux at compile time; `createDemo()` powers `--demo`, tests and CI screenshots.
- **Operation guards:** zombies cannot be terminated or suspended; suspended processes can only be resumed; ProcPilot refuses to terminate or suspend itself; system processes trigger a stronger confirmation dialog.
- **Graceful degradation:** access-denied processes still appear in the table (with empty path/command line where unreadable); failed actions display an explanatory message and refresh the view.

### Process control semantics

| Action | Windows | Linux |
|---|---|---|
| Terminate | `OpenProcess(PROCESS_TERMINATE)` + `TerminateProcess` | `kill(pid, SIGKILL)` |
| Suspend | `ntdll!NtSuspendProcess` (dynamically loaded) | `kill(pid, SIGSTOP)` |
| Resume | `ntdll!NtResumeProcess` (dynamically loaded) | `kill(pid, SIGCONT)` |

---

## Testing & CI

The repository includes a **zero-dependency C++ test suite** (`procpilot_core_tests`) registered with CTest:

```bash
ctest --test-dir build --output-on-failure
# 1/1 Test #1: procpilot_core_tests .............   Passed
# PASS  procpilot_core_tests (219 checks)
```

It covers:

1. **Formatting** — bytes, durations, percentages, start times
2. **Search engine** — free text, every field prefix, wildcards, negation, AND terms, scope filtering
3. **Sampler** — CPU delta maths across multiple logical CPUs, PID reuse (backwards CPU time), reset
4. **Demo backend** — dataset integrity, protected processes, suspend/resume/terminate lifecycle
5. **Model & proxy** — roles, filtering, scope, status filter, numeric sorting, PID lookup
6. **Exporter** — CSV quoting/escaping and JSON structure

GitHub Actions runs on every push and pull request (`.github/workflows/ci.yml`):

- **Linux (Ubuntu)** — installs Qt 6 from apt, configures with CMake + Ninja, builds with `-Wall -Wextra`, runs `ctest`, and renders with `--screenshot` under the offscreen platform as a smoke test
- **Windows (MSVC)** — installs Qt 6 (`win64_msvc2022_64`), builds with CMake, runs `ctest`, and renders the demo screenshot

---

## Project structure

```text
qt-process-manager/
├── CMakeLists.txt                  # core lib + GUI executable + CTest target
├── README.md
├── LICENSE                         # MIT
├── docs/
│   ├── screenshot.png              # main window (demo data, PID 6210 selected)
│   └── screenshot-search.png       # pid:6256 search result
├── src/
│   ├── main.cpp                    # QApplication, CLI parsing, screenshot mode
│   ├── core/
│   │   ├── ProcessInfo.h           # ProcessInfo, ProcessStatus, SystemInfo, roles
│   │   ├── ProcessBackend.h/.cpp   # abstract backend + factory + ProcessSampler
│   │   ├── ProcessBackendWindows.cpp
│   │   ├── ProcessBackendLinux.cpp
│   │   ├── ProcessBackendDemo.cpp  # 59-process synthetic dataset
│   │   ├── ProcessTableModel.h/.cpp
│   │   ├── ProcessFilterProxyModel.h/.cpp   # query parser, scope/status, sorting
│   │   ├── Exporter.h/.cpp         # CSV + JSON export
│   │   └── Format.h/.cpp           # bytes / duration / percent / start time
│   └── ui/
│       ├── Theme.h/.cpp            # dark palette, QSS, generated icons & arrow PNGs
│       ├── UsageBarDelegate.h/.cpp # inline CPU / memory bars in the table
│       ├── ProcessDetailsPanel.h/.cpp
│       └── MainWindow.h/.cpp       # header, search bar, table, details, menus, actions
└── tests/
    └── core_tests.cpp              # 219 checks, no external test framework
```

---

## Platform notes

- **Windows:** process enumeration uses `CreateToolhelp32Snapshot` (`PROCESSENTRY32W`), with executable paths from `QueryFullProcessImageNameW`, CPU times from `GetProcessTimes`, memory and I/O counters from `GetProcessMemoryInfo` / `GetProcessIoCounters` (`psapi` + Win32), priority from `GetPriorityClass`, and the owning account from the process token (cached per PID + start time). Suspend/resume call `NtSuspendProcess` / `NtResumeProcess` from `ntdll.dll`; Windows does not expose another process's command line without debug privileges, so the command line falls back to the executable path.
- **Linux:** processes are read from `/proc/<pid>/stat`, `/proc/<pid>/status`, `/proc/<pid>/cmdline`, `/proc/<pid>/exe`, `/proc/<pid>/io` and `/proc/<pid>/fd` where available; CPU usage is derived from `utime + stime` and `sysconf(_SC_CLK_TCK)`; `system` is set for root-owned processes. Terminate sends `SIGKILL`, suspend `SIGSTOP`, resume `SIGCONT`.
- **Demo mode** never touches the operating system: the 59-process dataset is generated in memory and suspend / resume / terminate only mutate that synthetic list. Protected synthetic PIDs (e.g. PID 4 `System`) reject termination, so the guard paths are testable too.
- **Permissions:** on real systems, reading another user's process metadata or signalling it may fail; ProcPilot shows whatever is readable and reports failures as non-fatal messages.

---

## License

[MIT](LICENSE) © 2026 ISSAM (issamdbg)
