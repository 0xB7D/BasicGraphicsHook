#include "Config.hpp"
#include "UI/OpenGLOverlay.hpp"

#if GRAPHICS_API == 1 && ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Platform.hpp"
#include "UI/Menu.hpp"

#include <GL/gl.h>
#include <imgui.h>
#include <backends/imgui_impl_opengl2.h>
#include <backends/imgui_impl_opengl3.h>

#include <cstdio>
#include <mutex>

namespace GraphicsHooks::Backend::Overlay
{
    namespace
    {
        HGLRC activeContext = nullptr;
        HDC activeDc = nullptr;
        bool initialized = false;
        bool modernRenderer = false;

        bool Initialize(HDC dc)
        {
            HGLRC context = wglGetCurrentContext();
            if (context == nullptr || wglGetCurrentDC() != dc)
            {
                return false;
            }

            HWND window = WindowFromDC(dc);
            if (!UI::Platform::Initialize(window))
            {
                return false;
            }

            // ImGui's OpenGL3 backend requires GL >= 3.0; legacy GL uses GL2.
            const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
            int major = 0;
            int minor = 0;
            if (version != nullptr)
            {
                // Windows MSVC prefers sscanf_s; numbers need no buffer sizes.
                #ifdef _MSC_VER
                sscanf_s(version, "%d.%d", &major, &minor);
                #else
                std::sscanf(version, "%d.%d", &major, &minor);
                #endif
            }

            modernRenderer = major >= 3;
            const bool success = modernRenderer
                ? ImGui_ImplOpenGL3_Init((major > 3 || (major == 3 && minor >= 3)) ? "#version 330" : "#version 130")
                : ImGui_ImplOpenGL2_Init();

            if (!success)
            {
                UI::Platform::Shutdown();
                return false;
            }

            activeContext = context;
            activeDc = dc;
            initialized = true;
            UI::RendererReady();
            Log::Write("OpenGL ImGui renderer initialized.");
            return true;
        }
    }

    void OnSwapBuffers(HDC dc)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (!initialized && !Initialize(dc))
        {
            return;
        }

        // OpenGL objects are owned by a context. Never draw in another context.
        if (wglGetCurrentContext() != activeContext || dc != activeDc || !UI::Platform::Drawable())
        {
            return;
        }

        if (modernRenderer)
        {
            ImGui_ImplOpenGL3_NewFrame();
        }
        else
        {
            ImGui_ImplOpenGL2_NewFrame();
        }

        UI::Platform::BeginFrame();
        if (UI::Platform::EndFrame())
        {
            if (modernRenderer)
            {
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            }
            else
            {
                ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
            }
        }
    }

    bool CanStop()
    {
        std::lock_guard lock(UI::Platform::Mutex());
        return !initialized || wglGetCurrentContext() == activeContext;
    }

    void Shutdown()
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (!initialized)
        {
            return;
        }

        UI::RendererStopping();
        // The graphics context may live on a render thread. Do NOT delete GL
        // objects from a random Stop() thread lacking that context.
        if (wglGetCurrentContext() == activeContext)
        {
            if (modernRenderer)
            {
                ImGui_ImplOpenGL3_Shutdown();
            }
            else
            {
                ImGui_ImplOpenGL2_Shutdown();
            }
        }
        else
        {
            Log::Write("OpenGL: Stop without a current rendering context; driver GL resources deferred to context destruction.");
        }
        UI::Platform::Shutdown();
        activeContext = nullptr;
        activeDc = nullptr;
        initialized = false;
    }
}
#elif GRAPHICS_API == 1
// The selected backend has ImGui disabled. Provide linkable no-op callbacks
// only for this API; other backends must not define these same symbols.
namespace GraphicsHooks::Backend::Overlay
{
    void OnSwapBuffers(HDC) {}
    void Shutdown() {}
}
#endif // GRAPHICS_API == 1
