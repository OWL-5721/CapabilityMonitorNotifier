#pragma once

#include <Windows.h>

class TrayIcon
{
public:

    TrayIcon();

    ~TrayIcon();

    bool Create(HWND hwnd, UINT callbackMessage);

    void Remove();

private:

    NOTIFYICONDATA m_nid{};
};