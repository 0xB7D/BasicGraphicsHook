// Replace Src/App.cpp with this file to plot recent ImGui frame intervals.
#include "GraphicsHook.hpp"
#if ENABLE_IMGUI
#include <imgui.h>
#include <array>

namespace GraphicsHooks::App
{
    namespace
    {
        std::array<float, 120> samples{};
        int next = 0;
        int count = 0;
    }

    void OnInitialize()
    {
        next = count = 0;
    }

    void OnRender()
    {
        samples[next] = ImGui::GetIO().DeltaTime * 1000.0f;
        next = (next + 1) % static_cast<int>(samples.size());
        if (count < static_cast<int>(samples.size())) ++count;
    }

    void OnMenu()
    {
        ImGui::Text("%s | Last %d frames", RendererName(), count);
        ImGui::PlotLines("##frameTime", samples.data(), count,
            count == static_cast<int>(samples.size()) ? next : 0,
            "Frame interval (ms)", 0.0f, FLT_MAX, ImVec2(-1, 96));
    }

    void OnShutdown()
    {
        next = count = 0;
    }
}
#endif
