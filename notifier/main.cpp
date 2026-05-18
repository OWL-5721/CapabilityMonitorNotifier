#include "NotificationManager.h"
#include "Logger.h"
#include "SingleInstance.h"
#include "StartupManager.h"

#include <Windows.h>
#include <objbase.h>

int WINAPI WinMain(
    HINSTANCE,
    HINSTANCE,
    LPSTR,
    int
)
{
    SingleInstance instance;

    if (instance.IsAlreadyRunning())
    {
        return 0;
    }

    // AUTO STARTUP REGISTRATION
    StartupManager::RegisterStartup();

    HRESULT hr = CoInitializeEx(
        nullptr,
        COINIT_APARTMENTTHREADED
    );

    if (FAILED(hr))
    {
        Logger::Error(
            "CoInitializeEx failed — toasts will not work"
        );

        return -1;
    }

    Logger::Info(
        "Notifier application started"
    );

    NotificationManager manager;

    if (!manager.Initialize())
    {
        Logger::Error(
            "Failed to initialize notifier"
        );

        CoUninitialize();

        return -1;
    }

    manager.Start();

    MSG msg{};
    BOOL result;

    while ((result = GetMessage(&msg, nullptr, 0, 0)) != 0)
    {
        if (result == -1)
        {
            Logger::Error(
                "GetMessage failed with error: "
                + std::to_string(GetLastError())
            );

            break;
        }

        TranslateMessage(&msg);

        DispatchMessage(&msg);
    }

    manager.Stop();

    Logger::Info(
        "Notifier application exiting"
    );

    CoUninitialize();

    return 0;
}