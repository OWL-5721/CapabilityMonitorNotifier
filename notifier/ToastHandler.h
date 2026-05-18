#pragma once

#include <wintoastlib.h>

#include <functional>

class ToastHandler :
    public WinToastLib::IWinToastHandler
{
public:

    using ResolveCallback =
        std::function<void(int)>;

public:

    ToastHandler(
        int alertId,
        ResolveCallback callback
    );

    void toastActivated() const override;

    void toastActivated(
        int actionIndex
    ) const override;

    void toastDismissed(
        WinToastDismissalReason state
    ) const override;

    void toastFailed() const override;

private:

    int m_alertId;

    ResolveCallback m_callback;
};