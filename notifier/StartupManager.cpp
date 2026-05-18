#include "StartupManager.h"

#include "Logger.h"

#include <Windows.h>

bool StartupManager::RegisterStartup()
{
    HKEY key = nullptr;

    LONG result =
        RegOpenKeyEx(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
            0,
            KEY_SET_VALUE,
            &key
        );

    if (result != ERROR_SUCCESS)
    {
        Logger::Error(
            "Failed to open startup registry key"
        );

        return false;
    }

    wchar_t path[MAX_PATH];

    GetModuleFileName(
        nullptr,
        path,
        MAX_PATH
    );

    result =
        RegSetValueEx(
            key,
            L"CapabilityMonitorNotifier",
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(path),
            static_cast<DWORD>(
                (wcslen(path) + 1)
                * sizeof(wchar_t)
                )
        );

    RegCloseKey(key);

    if (result != ERROR_SUCCESS)
    {
        Logger::Error(
            "Failed to register startup"
        );

        return false;
    }

    Logger::Info(
        "Startup registration successful"
    );

    return true;
}

bool StartupManager::RemoveStartup()
{
    HKEY key = nullptr;

    LONG result =
        RegOpenKeyEx(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
            0,
            KEY_SET_VALUE,
            &key
        );

    if (result != ERROR_SUCCESS)
    {
        return false;
    }

    result =
        RegDeleteValue(
            key,
            L"CapabilityMonitorNotifier"
        );

    RegCloseKey(key);

    return result == ERROR_SUCCESS;
}