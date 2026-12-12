#include "Core/Log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include "Config.hpp"
#include <cstdio>

namespace GraphicsHooks::Log
{
    void Write(const char* message)
    {
        char line[1024]{};
        std::snprintf(line, sizeof(line), "[GraphicsHook %s] %.940s\n",
            BGH_VERSION, message ? message : "(no details)");
        OutputDebugStringA(line);
#if BGH_CONSOLE_LOG
        const auto output = GetStdHandle(STD_ERROR_HANDLE);
        DWORD mode = 0;
        if (output && output != INVALID_HANDLE_VALUE && GetConsoleMode(output, &mode))
        {
            DWORD written = 0;
            WriteConsoleA(output, line, lstrlenA(line), &written, nullptr);
        }
#endif
    }
}
