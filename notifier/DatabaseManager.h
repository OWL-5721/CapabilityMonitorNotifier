#pragma once

#include "Alert.h"

#include <sqlite3.h>

#include <vector>
#include <string>
#include <mutex>

class DatabaseManager
{
public:

    DatabaseManager();

    ~DatabaseManager();

    bool Initialize();

    std::vector<Alert> GetOpenAlerts();

    bool UpdateLastNotified(
        int alertId,
        long long timestamp
    );

    bool ResolveAlert(int alertId);

private:

    bool ExecuteSimpleQuery(const std::string& sql);

private:

    sqlite3* m_db = nullptr;

    std::mutex m_mutex;
};