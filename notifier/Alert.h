#pragma once

#include <string>

struct Alert
{
    int id = 0;

    std::string process;

    std::string type;

    long long firstSeen = 0;

    long long lastSeen = 0;

    long long lastNotified = 0;

    std::string status;
};