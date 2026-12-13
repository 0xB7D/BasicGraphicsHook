#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    void OnInitialize()
    {
#if ENABLE_CONSOLE
        Log::Info("Console ready");
        Log::Success("Renderer initialized");
        Log::Warning("Sample warning");
        Log::Error("Sample error");
#endif
    }

    void OnRender() {}

    void OnMenu()
    {
#if ENABLE_CONSOLE
        if (ImGui::Button("Add entry")) Log::Info("New entry");
        ImGui::SameLine();
        if (ImGui::Button("Log + toast")) Log::Success("Settings saved", true);
        Nova::Console("Console");
#else
        ImGui::TextWrapped("Set ENABLE_CONSOLE to 1 in Src/Config.hpp and rebuild.");
#endif
    }

    void OnShutdown()
    {
#if ENABLE_CONSOLE
        Log::Clear();
#endif
    }
}
#endif
