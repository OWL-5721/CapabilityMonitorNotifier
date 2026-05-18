#include "ToastHandler.h"
#include "Logger.h"

ToastHandler::ToastHandler(
    int            alertId,
    ResolveCallback callback
)
    : m_alertId(alertId)
    , m_callback(callback)
{
}

void ToastHandler::toastActivated() const
{
    Logger::Info(
        "Toast clicked for alert ID: "
        + std::to_string(m_alertId)
    );
}

void ToastHandler::toastActivated(int actionIndex) const
{
    Logger::Info(
        "Toast action clicked for alert ID: "
        + std::to_string(m_alertId)
    );

    if (actionIndex == 0 && m_callback)
    {
        m_callback(m_alertId);
    }
}

void ToastHandler::toastDismissed(
    WinToastDismissalReason state
) const
{
    (void)state;

    Logger::Info(
        "Toast dismissed for alert ID: "
        + std::to_string(m_alertId)
    );
}

void ToastHandler::toastFailed() const
{
    Logger::Error(
        "Toast failed for alert ID: "
        + std::to_string(m_alertId)
    );
}