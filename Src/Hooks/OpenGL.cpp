#include "Config.hpp"

#if GRAPHICS_API == 1

#include "Core/Backend.hpp"
#include "Core/HookSupport.hpp"
#include "Core/Log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <atomic>
#include "UI/OpenGLOverlay.hpp"

namespace GraphicsHooks::Backend
{
    namespace
    {
        using SwapBuffersFunction = BOOL(WINAPI*)(HDC);

        SwapBuffersFunction originalSwapBuffers = nullptr;
        std::atomic_bool firstFrame = false;

        BOOL WINAPI HookedSwapBuffers(HDC deviceContext)
        {
            if (!firstFrame.exchange(true))
            {
                Log::Write("OpenGL: first SwapBuffers intercepted.");
            }

            Overlay::OnSwapBuffers(deviceContext);
            return originalSwapBuffers(deviceContext);
        }
    }

    bool Install()
    {
        const HMODULE gdi32 = GetModuleHandleW(L"gdi32.dll");
        const HMODULE module = gdi32 ? gdi32 : LoadLibraryW(L"gdi32.dll");

        if (module == nullptr)
        {
            Log::Write("OpenGL: gdi32.dll unavailable.");
            return false;
        }

        const FARPROC address = GetProcAddress(module, "SwapBuffers");

        // OpenGL applications typically present with GDI's SwapBuffers.
        return HookSupport::Create(
            reinterpret_cast<void*>(address),
            reinterpret_cast<void*>(&HookedSwapBuffers),
            reinterpret_cast<void**>(&originalSwapBuffers)
        );
    }

    void Shutdown()
    {
        Overlay::Shutdown();
    }

}

#endif // GRAPHICS_API == 1
