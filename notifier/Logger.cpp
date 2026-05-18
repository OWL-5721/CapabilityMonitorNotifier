#include "Logger.h"
#include "Config.h"

#include <fstream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace
{
    std::mutex g_logMutex;
}

static std::string CurrentTimestamp()
{
    auto now = std::chrono::system_clock::now();

    auto time = std::chrono::system_clock::to_time_t(now);

    std::tm localTime{};

    localtime_s(&localTime, &time);

    std::ostringstream oss;

    oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");

    return oss.str();
}

void Logger::Write(
    const std::string& level,
    const std::string& message
)
{
    std::lock_guard<std::mutex> lock(g_logMutex);

    std::ofstream file(
        Config::LOG_FILE_PATH,
        std::ios::app
    );

    if (!file.is_open())
    {
        return;
    }

    file
        << "["
        << CurrentTimestamp()
        << "] "
        << "["
        << level
        << "] "
        << message
        << std::endl;
}

void Logger::Info(const std::string& message)
{
    Write("INFO", message);
}

void Logger::Error(const std::string& message)
{
    Write("ERROR", message);
}