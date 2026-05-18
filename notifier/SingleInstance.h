#pragma once

#include <Windows.h>

class SingleInstance
{
public:

    SingleInstance();

    ~SingleInstance();

    bool IsAlreadyRunning() const;

private:

    HANDLE m_mutex = nullptr;

    bool m_alreadyRunning = false;
};