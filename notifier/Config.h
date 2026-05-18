#pragma once

#include <string>

namespace Config
{
    inline const std::string ALERT_DB_PATH =
        "C:\\ProgramData\\CapabilityMonitor\\alerts.db";

    inline const std::string LOG_FILE_PATH =
        "C:\\ProgramData\\CapabilityMonitor\\notifier.log";

    inline constexpr int POLL_INTERVAL_SECONDS = 30;

    inline constexpr int REMINDER_INTERVAL_SECONDS = 3600;

    inline constexpr int POPUP_WIDTH = 360;

    inline constexpr int POPUP_HEIGHT = 160;
}