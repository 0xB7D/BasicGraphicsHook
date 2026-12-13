#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    void OnInitialize() {}
    void OnRender() {}
    void OnShutdown() {}

    void OnMenu()
    {
#if USE_NOVA_UI
        const auto& theme = GetNovaTheme();
        static Nova::DropdownState deviceSearch, layerSearch;
        static int device = 0;
        static bool layers[] = {true, false, true, false, false};
        const char* devices[] = {"Main display", "Studio display", "Projector", "Virtual display",
                                 "Capture preview", "External monitor", "Tablet"};
        const char* names[] = {"Grid", "Labels", "Lines", "Guides", "Legend"};

        Nova::SearchDropdown("Output", devices, IM_ARRAYSIZE(devices), &device, deviceSearch, theme);
        Nova::MultiSelect("Layers", names, IM_ARRAYSIZE(names), layers, &layerSearch, theme);
        int enabled = 0;
        for (bool on : layers) if (on) ++enabled;
        Nova::ProgressBar("Active layers", float(enabled)/IM_ARRAYSIZE(layers), {}, theme);
        if (Nova::Button("Reset", {}, theme))
        {
            device = 0;
            for (int i=0; i<IM_ARRAYSIZE(layers); ++i) layers[i] = i == 0 || i == 2;
        }
#else
        ImGui::TextWrapped("Enable USE_NOVA_UI to try these controls.");
#endif
    }
}
#endif
