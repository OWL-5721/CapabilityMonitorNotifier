# CapabilityMonitor Notifier

A lightweight Windows tray application that polls the alert database written by the **CapabilityMonitor** service, delivers Windows toast notifications for open alerts, and lets the user resolve them with a single button click.

---

## How It Works

The Notifier runs silently as a system tray application. It periodically reads `alerts.db` (written by the CapabilityMonitor service), and for every unresolved alert that hasn't been notified recently, it fires a native Windows toast notification. Clicking **Resolve** on the toast marks the alert as resolved in the database.

**Cycle (every 30 seconds):**
1. Query `alerts.db` for all `OPEN` alerts.
2. For each alert, check whether enough time has passed since `last_notified` (default: 1 hour).
3. If yes → post a toast notification to the Windows Action Center.
4. Update `last_notified` to suppress duplicates until the next reminder window.

---

## Architecture

```
WinMain / main()
    ├── SingleInstance          — mutex guard, prevent duplicate processes
    ├── StartupManager          — registers/removes HKCU Run key
    └── NotificationManager
            ├── DatabaseManager         — SQLite read/write on alerts.db
            ├── TrayIcon                — Shell_NotifyIcon system tray entry
            ├── PollingLoop (thread)    — 30-second polling interval
            │       └── ProcessAlerts()
            │               └── ShowNotification()
            │                       └── ToastHandler    — WinToastLib callbacks
            └── MessageWindow (HWND_MESSAGE)
                    — WM_SHOW_ALERT, WM_TRAYICON, TaskbarCreated
```

### Components

| File | Responsibility |
|---|---|
| `NotificationManager.cpp` | Core orchestrator — polling loop, toast dispatch, tray lifecycle |
| `DatabaseManager.h` | SQLite wrapper — reads open alerts, updates `last_notified`, resolves alerts |
| `ToastHandler.cpp` | `IWinToastHandler` implementation — handles click, dismiss, and failure callbacks |
| `TrayIcon.cpp` | Creates and removes the system tray icon via `Shell_NotifyIcon` |
| `StartupManager.cpp` | Registers/removes `HKCU\...\Run\CapabilityMonitorNotifier` for auto-start |
| `SingleInstance.h` | Named mutex guard — ensures only one notifier process runs at a time |
| `Logger.cpp` | Thread-safe append logger → `C:\ProgramData\CapabilityMonitor\notifier.log` |
| `Config.h` | Central configuration constants |
| `RuntimeState.h` | Tracks popup visibility and last popup timestamp |

---

## Toast Notification

Each notification displays three lines:

```
Capability Alert
Process: <process name>
Type: <TIGHT LOOP | BURST LOOP | STEADY LOOP | ...>
```

With one action button: **Resolve**

Clicking **Resolve** calls `DatabaseManager::ResolveAlert()`, which sets `status = 'RESOLVED'` in `alerts.db`. The alert will no longer appear in subsequent polls.

---

## Deduplication

The Notifier has its own notification suppression layer on top of what the service already does:

- `ShouldNotify()` checks `alert.lastNotified` against `REMINDER_INTERVAL_SECONDS` (3600).
- If an alert was notified less than an hour ago, it is silently skipped.
- After dispatching a toast, `last_notified` is immediately updated so concurrent poll ticks don't double-fire.

---

## System Tray

Right-clicking the tray icon shows a context menu with a single **Exit** option. When the taskbar is recreated (e.g. after Explorer restart), the `TaskbarCreated` broadcast message triggers `RecreateSystemTray()` to restore the icon automatically.

---

## Configuration

All constants are in `Config.h`:

| Constant | Default | Meaning |
|---|---|---|
| `ALERT_DB_PATH` | `C:\ProgramData\CapabilityMonitor\alerts.db` | Shared alert database (written by service) |
| `LOG_FILE_PATH` | `C:\ProgramData\CapabilityMonitor\notifier.log` | Notifier log file |
| `POLL_INTERVAL_SECONDS` | 30 | How often to check for new alerts |
| `REMINDER_INTERVAL_SECONDS` | 3600 | Minimum time between repeat notifications for the same alert |
| `POPUP_WIDTH` | 360 | Reserved popup width (px) |
| `POPUP_HEIGHT` | 160 | Reserved popup height (px) |

---

## Output Files

| Path | Contents |
|---|---|
| `C:\ProgramData\CapabilityMonitor\alerts.db` | Shared alert store (read + updated by Notifier) |
| `C:\ProgramData\CapabilityMonitor\notifier.log` | Notifier application log |

---

## Auto-Start

`StartupManager::RegisterStartup()` writes the executable path to:

```
HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run
  CapabilityMonitorNotifier = "C:\Path\To\Notifier.exe"
```

Call `StartupManager::RemoveStartup()` to unregister.

---

## Single Instance Guard

`SingleInstance` creates a named Windows mutex on startup. If the mutex already exists, `IsAlreadyRunning()` returns `true` and the process exits immediately, preventing duplicate tray icons and double notifications.

---

## Dependencies

- **SQLite3** — reading and updating `alerts.db`
- **WinToastLib** — native Windows toast notifications via the Windows Runtime toast API
- **Windows Shell API** (`shellapi.h`) — system tray icon management
- **Windows Registry API** — startup registration

---

## Building

The project targets Windows and requires:

- MSVC (Visual Studio 2019+ recommended)
- SQLite3 headers and library
- [WinToastLib](https://github.com/mohabouje/WinToast) headers and library
- C++17 or later
- Linker: `shell32.lib`, `ole32.lib`, `shlwapi.lib`

---

## Related Project

**CapabilityMonitor** — the Windows service that monitors process activity, detects looping patterns, and writes alerts to `alerts.db`. The Notifier is a read/notify companion to that service and has no detection logic of its own. See `README.md - CapabilityAccessManagerMonitor`.
