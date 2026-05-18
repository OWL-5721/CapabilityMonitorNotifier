#include "DatabaseManager.h"

#include "Config.h"
#include "Logger.h"

#include <sstream>

DatabaseManager::DatabaseManager()
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_db)
    {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

bool DatabaseManager::Initialize()
{
    if (m_db)
    {
        Logger::Info("DatabaseManager already initialized — skipping");
        return true;
    }

    int rc = sqlite3_open_v2(
        Config::ALERT_DB_PATH.c_str(),
        &m_db,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX,
        nullptr
    );

    if (rc != SQLITE_OK)
    {
        Logger::Error("Failed to open alerts database: " +
            Config::ALERT_DB_PATH);
        return false;
    }

    sqlite3_busy_timeout(m_db, 5000);

    Logger::Info("alerts.db opened successfully");

    if (!ExecuteSimpleQuery("PRAGMA journal_mode=WAL;"))
        Logger::Error("Failed to enable WAL mode");

    if (!ExecuteSimpleQuery("PRAGMA synchronous=NORMAL;"))
        Logger::Error("Failed to set synchronous mode");

    return true;
}

bool DatabaseManager::ExecuteSimpleQuery(const std::string& sql)
{
    char* errorMessage = nullptr;

    int rc = sqlite3_exec(
        m_db,
        sql.c_str(),
        nullptr,
        nullptr,
        &errorMessage
    );

    if (rc != SQLITE_OK)
    {
        if (errorMessage)
        {
            Logger::Error(errorMessage);
            sqlite3_free(errorMessage);
        }
        return false;
    }

    return true;
}

static std::string SafeText(sqlite3_stmt* stmt, int col)
{
    const unsigned char* text = sqlite3_column_text(stmt, col);
    return text ? reinterpret_cast<const char*>(text) : "";
}

std::vector<Alert> DatabaseManager::GetOpenAlerts()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    std::vector<Alert> alerts;

    const char* sql =
        "SELECT "
        "  id, process, type, "
        "  first_seen, last_seen, last_notified, "
        "  status "
        "FROM alerts "
        "WHERE status = 'OPEN';";

    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK)
    {
        Logger::Error("Failed to prepare GetOpenAlerts query");
        return alerts;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        Alert alert;

        alert.id = sqlite3_column_int(stmt, 0);

        alert.process = SafeText(stmt, 1);
        alert.type = SafeText(stmt, 2);

        alert.firstSeen = sqlite3_column_int64(stmt, 3);
        alert.lastSeen = sqlite3_column_int64(stmt, 4);
        alert.lastNotified = sqlite3_column_int64(stmt, 5);

        alert.status = SafeText(stmt, 6);

        alerts.push_back(alert);
    }

    sqlite3_finalize(stmt);

    return alerts;
}

bool DatabaseManager::UpdateLastNotified(
    int alertId,
    long long timestamp
)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql =
        "UPDATE alerts "
        "SET last_notified = ? "
        "WHERE id = ?;";

    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK)
    {
        Logger::Error("Failed to prepare UpdateLastNotified");
        return false;
    }

    sqlite3_bind_int64(stmt, 1, timestamp);
    sqlite3_bind_int(stmt, 2, alertId);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);

    if (success)
    {
        Logger::Info(
            "Updated last_notified for alert ID: "
            + std::to_string(alertId)
        );
    }

    return success;
}

bool DatabaseManager::ResolveAlert(int alertId)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql =
        "UPDATE alerts "
        "SET status = 'RESOLVED' "
        "WHERE id = ?;";

    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK)
    {
        Logger::Error("Failed to prepare ResolveAlert");
        return false;
    }

    sqlite3_bind_int(stmt, 1, alertId);

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);

    sqlite3_finalize(stmt);

    if (success)
    {
        Logger::Info(
            "Resolved alert ID: " + std::to_string(alertId)
        );
    }

    return success;
}