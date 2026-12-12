#pragma once

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <mutex>

namespace GraphicsHooks::UI::Platform
{
    // All ImGui context operations (including the subclass WndProc) must use
    // the same recursive lock. Rendering is performed by the selected hook.
    std::recursive_mutex& Mutex();

    // Creates the shared ImGui context / Win32 input layer, once.
    bool Initialize(HWND window);

    // Call renderer-specific NewFrame() BEFORE this function.
    void BeginFrame();

    // Builds the shared menu, ImGui::Render(), and returns true when visible.
    bool EndFrame();

    // Restore the original WndProc and remove the Win32/ImGui context.
    // The selected renderer must call its own Shutdown() first.
    void Shutdown();

    bool Drawable();
    bool CanDetach();
    HWND Window();
}
