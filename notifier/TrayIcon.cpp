#include "TrayIcon.h"
#include <shellapi.h>

TrayIcon::TrayIcon()
{
}

TrayIcon::~TrayIcon()
{
    Remove();
}

bool TrayIcon::Create(HWND hwnd, UINT callbackMessage)
{
    ZeroMemory(&m_nid, sizeof(m_nid));

    m_nid.cbSize = sizeof(NOTIFYICONDATA);
    m_nid.hWnd = hwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    m_nid.uCallbackMessage = callbackMessage;

    m_nid.hIcon = LoadIcon(nullptr, IDI_INFORMATION);

    wcscpy_s(m_nid.szTip, L"Capability Monitor Notifier");

    Shell_NotifyIcon(NIM_DELETE, &m_nid);

    return Shell_NotifyIcon(NIM_ADD, &m_nid) == TRUE;
}

void TrayIcon::Remove()
{
    Shell_NotifyIcon(NIM_DELETE, &m_nid);
}