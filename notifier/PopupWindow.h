#pragma once

#include "Alert.h"

#include <Windows.h>

#include <functional>
#include <string>

class PopupWindow
{
public:

    using ResolveCallback =
        std::function<void(int)>;

public:

    PopupWindow(
        const Alert& alert,
        ResolveCallback callback
    );

    bool Create(HINSTANCE hInstance);

    void Show();

    HWND GetHandle() const;

private:

    static LRESULT CALLBACK WindowProc(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    LRESULT HandleMessage(
        HWND hwnd,
        UINT message,
        WPARAM wParam,
        LPARAM lParam
    );

    void CreateControls(HWND hwnd);

private:

    Alert m_alert;

    ResolveCallback m_callback;

    HWND m_hwnd = nullptr;

    HWND m_buttonResolve = nullptr;

    HWND m_labelProcess = nullptr;

    HWND m_labelType = nullptr;
};