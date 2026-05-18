#include "PopupWindow.h"

#include "Config.h"
#include "Logger.h"

#include <string>

#define IDC_RESOLVE_BUTTON 1001

PopupWindow::PopupWindow(
    const Alert& alert,
    ResolveCallback callback
)
    :
    m_alert(alert),
    m_callback(callback)
{
}

bool PopupWindow::Create(HINSTANCE hInstance)
{
    const wchar_t CLASS_NAME[] =
        L"CapabilityMonitorPopup";

    static bool classRegistered = false;

    if (!classRegistered)
    {
        WNDCLASS wc{};

        wc.lpfnWndProc = PopupWindow::WindowProc;

        wc.hInstance = hInstance;

        wc.lpszClassName = CLASS_NAME;

        wc.hCursor = LoadCursor(
            nullptr,
            IDC_ARROW
        );

        wc.hbrBackground =
            (HBRUSH)(COLOR_WINDOW + 1);

        RegisterClass(&wc);

        classRegistered = true;
    }

    m_hwnd = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME,
        L"Capability Alert",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        Config::POPUP_WIDTH,
        Config::POPUP_HEIGHT,
        nullptr,
        nullptr,
        hInstance,
        this
    );

    if (!m_hwnd)
    {
        Logger::Error(
            "Failed to create popup window"
        );

        return false;
    }

    return true;
}

void PopupWindow::Show()
{
    ShowWindow(m_hwnd, SW_SHOW);

    UpdateWindow(m_hwnd);
}

HWND PopupWindow::GetHandle() const
{
    return m_hwnd;
}

LRESULT CALLBACK PopupWindow::WindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    PopupWindow* popup = nullptr;

    if (message == WM_NCCREATE)
    {
        CREATESTRUCT* createStruct =
            reinterpret_cast<CREATESTRUCT*>(lParam);

        popup =
            static_cast<PopupWindow*>(
                createStruct->lpCreateParams
                );

        SetWindowLongPtr(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(popup)
        );

        popup->m_hwnd = hwnd;
    }
    else
    {
        popup =
            reinterpret_cast<PopupWindow*>(
                GetWindowLongPtr(
                    hwnd,
                    GWLP_USERDATA
                )
                );
    }

    if (popup)
    {
        return popup->HandleMessage(
            hwnd,
            message,
            wParam,
            lParam
        );
    }

    return DefWindowProc(
        hwnd,
        message,
        wParam,
        lParam
    );
}

LRESULT PopupWindow::HandleMessage(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (message)
    {
    case WM_CREATE:
    {
        CreateControls(hwnd);

        Logger::Info(
            "Popup created for alert ID: "
            + std::to_string(m_alert.id)
        );

        return 0;
    }

    case WM_COMMAND:
    {
        int controlId = LOWORD(wParam);

        if (controlId == IDC_RESOLVE_BUTTON)
        {
            Logger::Info(
                "Resolve clicked for alert ID: "
                + std::to_string(m_alert.id)
            );

            if (m_callback)
            {
                m_callback(m_alert.id);
            }

            DestroyWindow(hwnd);

            return 0;
        }

        break;
    }

    case WM_CLOSE:
    {
        DestroyWindow(hwnd);

        return 0;
    }

    case WM_DESTROY:
    {
        Logger::Info(
            "Popup destroyed for alert ID: "
            + std::to_string(m_alert.id)
        );

        return 0;
    }
    }

    return DefWindowProc(
        hwnd,
        message,
        wParam,
        lParam
    );
}

void PopupWindow::CreateControls(HWND hwnd)
{
    std::wstring processText =
        L"Process: "
        + std::wstring(
            m_alert.process.begin(),
            m_alert.process.end()
        );

    std::wstring typeText =
        L"Type: "
        + std::wstring(
            m_alert.type.begin(),
            m_alert.type.end()
        );

    m_labelProcess = CreateWindow(
        L"STATIC",
        processText.c_str(),
        WS_VISIBLE | WS_CHILD,
        20,
        20,
        300,
        25,
        hwnd,
        nullptr,
        nullptr,
        nullptr
    );

    m_labelType = CreateWindow(
        L"STATIC",
        typeText.c_str(),
        WS_VISIBLE | WS_CHILD,
        20,
        50,
        300,
        25,
        hwnd,
        nullptr,
        nullptr,
        nullptr
    );

    m_buttonResolve = CreateWindow(
        L"BUTTON",
        L"Resolve",
        WS_TABSTOP
        | WS_VISIBLE
        | WS_CHILD
        | BS_DEFPUSHBUTTON,
        20,
        90,
        120,
        35,
        hwnd,
        (HMENU)IDC_RESOLVE_BUTTON,
        nullptr,
        nullptr
    );
}