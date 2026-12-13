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
        static bool grid = true, labels = true, guides = false;
        Nova::LayoutOptions layout;
        layout.Resizable = true;
        if (Nova::BeginColumns("workspace", 2, layout, theme))
        {
            if (Nova::BeginCard("Layers", theme))
            {
                Nova::ToggleOptions toggle;
                toggle.AlignRight = true;
                Nova::Toggle("Grid", &grid, toggle, theme);
                Nova::Toggle("Labels", &labels, toggle, theme);
                Nova::Toggle("Guides", &guides, toggle, theme);
            }
            Nova::EndCard();
            Nova::NextColumn();
            if (Nova::BeginCard("Overview", theme))
            {
                const int count = grid + labels + guides;
                Nova::ProgressBar("Active", count / 3.f, {}, theme);
                Nova::Gap(4, theme);
                const char* status[] = {"All hidden", "1 of 3 visible", "2 of 3 visible", "All visible"};
                Nova::AlignedText(status[count], Nova::Align::Center, Nova::Align::Center, 40, theme);
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
        Nova::Gap(4, theme);
        Nova::ButtonOptions primary;
        primary.Accent = true;
        if (Nova::Button("Show all", primary, theme))
            grid = labels = guides = true;
        Nova::SameLine(8, theme);
        if (Nova::Button("Reset", {}, theme))
        {
            grid = labels = true;
            guides = false;
        }
#else
        ImGui::TextWrapped("Enable USE_NOVA_UI for the layout example.");
#endif
    }
}
#endif
