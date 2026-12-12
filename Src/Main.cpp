#include "Config.hpp"
#include "Core/Manager.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <mutex>

namespace
{
    HANDLE startup = nullptr;
    std::mutex stopMutex;
}

#if defined(_MSC_VER) && defined(_M_IX86)
#pragma comment(linker, "/EXPORT:GraphicsHook_TryStop=_GraphicsHook_TryStop@0")
#endif

// Exported for hosts that prefer explicit lifecycle control.
// Stop must be called before FreeLibrary, not from DllMain.
extern "C" __declspec(dllexport) BOOL WINAPI GraphicsHook_Start()
{
    return GraphicsHooks::Manager::Start() ? TRUE : FALSE;
}

extern "C" __declspec(dllexport) BOOL WINAPI GraphicsHook_TryStop()
{
    const std::lock_guard lock(stopMutex);
    if (startup)
    {
        if (WaitForSingleObject(startup, 5000) != WAIT_OBJECT_0) return FALSE;
        CloseHandle(startup);
        startup = nullptr;
    }
    return GraphicsHooks::Manager::Stop() ? TRUE : FALSE;
}

extern "C" __declspec(dllexport) void WINAPI GraphicsHook_Stop()
{
    GraphicsHook_TryStop();
}

namespace
{
    DWORD WINAPI StartupWorker(LPVOID)
    {
        GraphicsHook_Start();
        return 0;
    }
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(module);

#if HOOK_AUTO_START
        // Never create graphics devices or patch functions under loader lock.
        // The worker can run after the loader releases its lock.
        startup = CreateThread(nullptr, 0, StartupWorker, nullptr, 0, nullptr);
#endif
    }

    // Do not call GraphicsHook_Stop() on DLL_PROCESS_DETACH: the loader lock
    // makes many graphics / hook / synchronization operations unsafe here.
    return TRUE;
}
