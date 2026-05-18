#pragma once

#include <chrono>

struct RuntimeState
{
    bool popupVisible = false;

    std::chrono::system_clock::time_point lastPopupTime;
};