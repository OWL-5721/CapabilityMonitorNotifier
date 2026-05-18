#include "SingleInstance.h"
#include "Logger.h"

SingleInstance::SingleInstance()
{
    m_mutex = CreateMutex(
        nullptr,
        TRUE,
        L"Global\\CapabilityMonitorNotifier"
    );

    if (!m_mutex)
    {
        Logger::Error(
            "SingleInstance: CreateMutex failed, error="
            + std::to_string(GetLastError())
            + " — single-instance guard inactive"
        );

        m_alreadyRunning = false;
        return;
    }

    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        m_alreadyRunning = true;

        CloseHandle(m_mutex);
        m_mutex = nullptr;
    }
}

SingleInstance::~SingleInstance()
{
    if (m_mutex)
    {
        ReleaseMutex(m_mutex);
        CloseHandle(m_mutex);
        m_mutex = nullptr;
    }
}

bool SingleInstance::IsAlreadyRunning() const
{
    return m_alreadyRunning;
}