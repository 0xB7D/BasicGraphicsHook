#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
#include <imgui.h>
#include <cstdio>

namespace GraphicsHooks::App
{
    namespace
    {
        bool showFPS = false;
    }

    void OnInitialize()
    {
        // Initialize application resources here.
    }

    void OnRender()
    {
        if (showFPS)
        {
            char text[48]{};
            const float fps = ImGui::GetIO().Framerate;
            std::snprintf(text, sizeof(text), "%.1f FPS", fps);
            ImGui::GetForegroundDrawList()->AddText(ImVec2(12, 12), IM_COL32_WHITE, text);
        }
    }

    void OnMenu()
    {
        ImGui::Text("Renderer: %s", RendererName());
#if BGH_FRAME_STATS
        const float fps = ImGui::GetIO().Framerate;
        ImGui::Text("%.1f FPS  |  %.2f ms/frame", fps, fps > 0 ? 1000.0f / fps : 0.0f);
#endif
        ImGui::Separator();
#if USE_NOVA_UI
        Nova::ToggleOptions options;
        options.AlignRight = true;
        Nova::Toggle("Show FPS", &showFPS, options, GetNovaTheme());
#else
        ImGui::Checkbox("Show FPS", &showFPS);
#endif
    }

    void OnShutdown()
    {
        // Release application resources here.
    }
}
#endif
