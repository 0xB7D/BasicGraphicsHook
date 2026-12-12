// Replace Src/App.cpp with this file. Keep only one callback implementation.
#include "GraphicsHook.hpp"
#if ENABLE_IMGUI
#include <imgui.h>

namespace GraphicsHooks::App
{
    void OnInitialize()
    {
    }

    void OnRender()
    {
    }

    void OnMenu()
    {
        ImGui::Text("BasicGraphicsHook %s", FrameworkVersion);
        ImGui::Text("Renderer: %s", RendererName());
    }

    void OnShutdown()
    {
    }
}
#endif
