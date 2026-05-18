#pragma once

#include <Windows.h>

#include "DatabaseManager.h"
#include "TrayIcon.h"

#include <thread>
#include <atomic>
#include <mutex>

class NotificationManager
{
public:

    NotificationManager();

    ~NotificationManager();

    bool Initialize();

    void Start();

    void Stop();

    void ShowNotification(const Alert& alert);

    void RecreateSystemTray();

private:

    void PollingLoop();

    void ProcessAlerts();

    bool ShouldNotify(const Alert& alert);

    void OnAlertResolved(int alertId);

private:

    DatabaseManager m_database;

    std::thread       m_pollingThread;

    std::atomic<bool> m_running = false;
    std::atomic<bool> m_stopping = false;

    std::mutex m_mutex;

    HWND m_messageWindow = nullptr;

    TrayIcon m_trayIcon;

    UINT m_wmTaskbarCreated = 0;
};