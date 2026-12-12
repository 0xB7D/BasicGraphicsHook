#pragma once
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
namespace GraphicsHooks::Backend::Overlay
{
    void OnSwapBuffers(HDC dc);
    bool CanStop();
    void Shutdown();
}
