#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
#include <imgui.h>

namespace GraphicsHooks::App
{
    void OnInitialize() {}
    void OnRender() {}
    void OnShutdown() {}

    void OnMenu()
    {
#if USE_NOVA_UI
        const auto& theme = GetNovaTheme();
        static int section = 0;
        static int page = 0;
        static bool enabled = true;
        const Nova::TabItem sections[] = {{"Preview"}, {"Settings"}};
        Nova::AnimatedTabs("sections", sections, 2, &section, theme);

        Nova::BeginTabContent("section-fade", section, theme);
        if (section == 0)
        {
            const Nova::TabItem pages[] = {{"General"}, {"Alerts"}};
            Nova::Sidebar("pages", pages, 2, &page, 96, theme);
            ImGui::SameLine();
            ImGui::BeginGroup();
            Nova::BeginTabContent("page-fade", page, theme);
            if (Nova::BeginCard(page == 0 ? "Options" : "Notifications", theme))
            {
                if (page == 0)
                {
                    Nova::Toggle("Enabled", &enabled, {}, theme);
                    Nova::Tooltip("Allow the preview to send a sample notification.", theme);
                }
                else
                {
                    ImGui::BeginDisabled(!enabled);
                    if (Nova::Button("Preview", {}, theme))
                        Notify(Toast::Success, "Notifications enabled");
                    Nova::Tooltip(enabled ? "Send a sample toast." : "Enable alerts under General.", theme);
                    ImGui::EndDisabled();
                }
            }
            Nova::EndCard();
            Nova::EndTabContent();
            ImGui::EndGroup();
        }
        else
        {
            if (Nova::BeginCard("Colors", theme))
            {
                AccentPicker();
                if (Nova::Button("Reset accent", {}, theme)) ResetAccent();
            }
            Nova::EndCard();
        }
        Nova::EndTabContent();
#else
        ImGui::TextWrapped("Enable USE_NOVA_UI to try the NovaUI components.");
#endif
    }
}
#endif
