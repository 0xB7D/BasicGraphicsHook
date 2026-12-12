#include "Config.hpp"
#include "Core/Manager.hpp"
#include "Core/Backend.hpp"
#include "Core/Log.hpp"
#include "UI/Platform.hpp"
#if ENABLE_IMGUI && GRAPHICS_API == 1
#include "UI/OpenGLOverlay.hpp"
#elif ENABLE_IMGUI && GRAPHICS_API == 12
#include "UI/DX12Overlay.hpp"
#endif
#include <MinHook.h>
#include <mutex>

namespace GraphicsHooks::Manager
{
    namespace
    {
        enum class State { Idle, Running, DisablePending, CleanupPending, ReleasePending };
        State state = State::Idle;
        std::mutex stateMutex;

        bool Finish()
        {
            const auto result = MH_Uninitialize();
            if (result != MH_OK)
            {
                state = State::ReleasePending;
                Log::Write(MH_StatusToString(result));
                return false;
            }
            state = State::Idle;
            return true;
        }

        // Host must quiesce rendering and window callbacks before stopping.
        bool StopLocked()
        {
            if (state == State::Idle) return true;
            if (state == State::ReleasePending) return Finish();

            if (!UI::Platform::CanDetach())
            {
                Log::Write("Win32: remove the newer window subclass before stopping.");
                return false;
            }
#if ENABLE_IMGUI && GRAPHICS_API == 1
            if (!Backend::Overlay::CanStop())
            {
                Log::Write("OpenGL: retry Stop with the original context current.");
                return false;
            }
#elif ENABLE_IMGUI && GRAPHICS_API == 12
            if (!Backend::Overlay::CanStop())
            {
                Log::Write("DX12: waiting for GPU completion. Retry Stop.");
                return false;
            }
#endif
            if (state != State::CleanupPending)
            {
                state = State::DisablePending;
                const auto status = MH_DisableHook(MH_ALL_HOOKS);
                if (status != MH_OK && status != MH_ERROR_DISABLED)
                {
                    Log::Write(MH_StatusToString(status));
                    return false;
                }
                state = State::CleanupPending;
                Backend::Shutdown();
            }
            // A previous window restoration may have failed after renderer cleanup.
            if (UI::Platform::Window()) UI::Platform::Shutdown();
            if (UI::Platform::Window()) return false;
            if (!Finish()) return false;
            Log::Write("Shutdown complete.");
            return true;
        }
    }

    bool Start()
    {
        const std::lock_guard lock(stateMutex);
        if (state == State::Running) return true;
        if (state != State::Idle)
        {
            Log::Write("Cleanup pending. Retry Stop before Start.");
            return false;
        }
        if (const auto status = MH_Initialize(); status != MH_OK)
        {
            Log::Write(MH_StatusToString(status));
            return false;
        }
        if (!Backend::Install())
        {
            Log::Write("Backend setup failed.");
            Finish();
            return false;
        }
        state = State::DisablePending;
        if (const auto status = MH_EnableHook(MH_ALL_HOOKS); status != MH_OK)
        {
            Log::Write(MH_StatusToString(status));
            StopLocked();
            return false;
        }
        state = State::Running;
        Log::Write("Selected backend installed and enabled.");
        return true;
    }

    bool Stop()
    {
        const std::lock_guard lock(stateMutex);
        return StopLocked();
    }
}
