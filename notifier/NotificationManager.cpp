#include "NotificationManager.h"

#include "Config.h"
#include "Logger.h"
#include "ToastHandler.h"
#include "Utils.h"

#include <wintoastlib.h>
#include <chrono>
#include <ctime>

using namespace WinToastLib;


constexpr UINT WM_SHOW_ALERT = WM_APP + 1;
constexpr UINT WM_TRAYICON = WM_APP + 2;

static UINT g_wmTaskbarCreated = 0;

LRESULT CALLBACK MessageWindowProc(
    HWND   hwnd,
    UINT   msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    auto* manager = reinterpret_cast<NotificationManager*>(
        GetWindowLongPtr(hwnd, GWLP_USERDATA)
        );

    if (msg == WM_CLOSE)
    {
        PostQuitMessage(0);
        return 0;
    }

    if (msg == WM_SHOW_ALERT)
    {
        if (manager)
        {
            Alert* alert = reinterpret_cast<Alert*>(lParam);
            manager->ShowNotification(*alert);
            delete alert; 
        }
        return 0;
    }

    if (msg == WM_TRAYICON)
    {
        if (LOWORD(lParam) == WM_RBUTTONUP)
        {
            HMENU menu = CreatePopupMenu();
            AppendMenu(menu, MF_STRING, 1, L"Exit");

            POINT pt{};
            GetCursorPos(&pt);
            SetForegroundWindow(hwnd);

            int cmd = TrackPopupMenu(
                menu,
                TPM_RETURNCMD | TPM_NONOTIFY,
                pt.x, pt.y,
                0, hwnd, nullptr
            );

            DestroyMenu(menu);

            if (cmd == 1)
                PostQuitMessage(0);
        }
        return 0;
    }

    if (g_wmTaskbarCreated != 0 &&
        msg == g_wmTaskbarCreated &&
        manager)
    {
        manager->RecreateSystemTray();
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

NotificationManager::NotificationManager()
{
}

NotificationManager::~NotificationManager()
{
    Stop();
}

bool NotificationManager::Initialize()
{
    if (!m_database.Initialize())
        return false;

    g_wmTaskbarCreated = RegisterWindowMessage(L"TaskbarCreated");
    m_wmTaskbarCreated = g_wmTaskbarCreated;

    auto* instance = WinToast::instance();
    instance->setAppName(L"Capability Monitor");

    const auto aumi = WinToast::configureAUMI(
        L"CapabilityMonitor",
        L"CapabilityMonitor",
        L"Notifier",
        L"1.0"
    );
    instance->setAppUserModelId(aumi);

    if (!instance->initialize())
    {
        Logger::Error("Failed to initialize WinToast");
        return false;
    }

    WNDCLASS wc{};
    wc.lpfnWndProc = MessageWindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"CapabilityMonitorHiddenWindow";
    RegisterClass(&wc);  // Safe to ignore if already registered

    m_messageWindow = CreateWindowEx(
        0,
        wc.lpszClassName,
        L"",
        0,
        0, 0, 0, 0,
        HWND_MESSAGE,
        nullptr,
        wc.hInstance,
        nullptr
    );

    if (!m_messageWindow)
    {
        Logger::Error("Failed to create message window");
        return false;
    }

    SetWindowLongPtr(
        m_messageWindow,
        GWLP_USERDATA,
        reinterpret_cast<LONG_PTR>(this)
    );

    if (!m_trayIcon.Create(m_messageWindow, WM_TRAYICON))
        Logger::Error("Failed to create tray icon");

    Logger::Info("NotificationManager initialized");
    return true;
}

void NotificationManager::RecreateSystemTray()
{
    Logger::Info("Taskbar recreated — restoring tray icon");

    if (!m_trayIcon.Create(m_messageWindow, WM_TRAYICON))
        Logger::Error("Failed to restore tray icon after taskbar restart");
}

void NotificationManager::Start()
{
    m_running = true;

    m_pollingThread = std::thread(
        &NotificationManager::PollingLoop, this
    );

    Logger::Info("Notification polling started");
}

void NotificationManager::Stop()
{
    if (m_stopping.exchange(true))
        return;  

    Logger::Info("Stopping NotificationManager");

    m_running = false;

    if (m_pollingThread.joinable())
        m_pollingThread.join();

    m_trayIcon.Remove();

    if (m_messageWindow)
    {
        DestroyWindow(m_messageWindow);
        m_messageWindow = nullptr;
    }

    Logger::Info("NotificationManager stopped");
}

void NotificationManager::PollingLoop()
{
    while (m_running)
    {
        try
        {
            ProcessAlerts();
        }
        catch (...)
        {
            Logger::Error("Unhandled exception in polling loop");
        }

        std::this_thread::sleep_for(
            std::chrono::seconds(Config::POLL_INTERVAL_SECONDS)
        );
    }
}

void NotificationManager::ProcessAlerts()
{
    auto alerts = m_database.GetOpenAlerts();

    for (const auto& alert : alerts)
    {
        if (!ShouldNotify(alert))
            continue;

        if (m_stopping)
            return;

        Alert* alertCopy = new Alert(alert);

        PostMessage(
            m_messageWindow,
            WM_SHOW_ALERT,
            0,
            reinterpret_cast<LPARAM>(alertCopy)
        );

        long long now = static_cast<long long>(std::time(nullptr));
        m_database.UpdateLastNotified(alert.id, now);
    }
}

bool NotificationManager::ShouldNotify(const Alert& alert)
{
    long long now = static_cast<long long>(std::time(nullptr));
    long long elapsed = now - alert.lastNotified;

    if (alert.lastNotified != 0 &&
        elapsed < Config::REMINDER_INTERVAL_SECONDS)
    {
        return false;
    }

    return true;
}

void NotificationManager::ShowNotification(const Alert& alert)
{
    WinToastTemplate toast(WinToastTemplate::Text04);

    toast.setTextField(
        L"Capability Alert",
        WinToastTemplate::FirstLine
    );

    std::wstring processLine =
        L"Process: " + Utils::StringToWide(alert.process);

    std::wstring typeLine =
        L"Type: " + Utils::StringToWide(alert.type);

    toast.setTextField(processLine, WinToastTemplate::SecondLine);
    toast.setTextField(typeLine, WinToastTemplate::ThirdLine);

    toast.addAction(L"Resolve");

    auto* handler = new ToastHandler(
        alert.id,
        [this](int id) { OnAlertResolved(id); }
    );

    INT64 toastId = WinToast::instance()->showToast(toast, handler);

    if (toastId < 0)
    {
        Logger::Error(
            "Failed to show toast for alert ID: "
            + std::to_string(alert.id)
        );
        return;
    }

    Logger::Info(
        "Toast shown for alert ID: " + std::to_string(alert.id)
    );
}

void NotificationManager::OnAlertResolved(int alertId)
{
    m_database.ResolveAlert(alertId);
    Logger::Info("Alert resolved: " + std::to_string(alertId));
}