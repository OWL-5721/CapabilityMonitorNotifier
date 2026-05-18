#pragma once

#include <string>
#include <Windows.h>

namespace Utils
{
    inline std::wstring StringToWide(const std::string& str)
    {
        if (str.empty())
            return {};

        int size = MultiByteToWideChar(
            CP_ACP,
            0,
            str.c_str(),
            static_cast<int>(str.size()),
            nullptr,
            0
        );

        if (size <= 0)
            return {};

        std::wstring result(size, L'\0');

        MultiByteToWideChar(
            CP_ACP,
            0,
            str.c_str(),
            static_cast<int>(str.size()),
            result.data(),
            size
        );

        return result;
    }
}