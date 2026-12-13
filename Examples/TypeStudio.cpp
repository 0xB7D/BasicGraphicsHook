#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
// The standalone demo supplies this optional font. Otherwise use ImGui's built-in bitmap font.
#if __has_include("StudioFont.hpp")
#include "StudioFont.hpp"
#endif
namespace GraphicsHooks::App
{
#ifdef BGH_STUDIO_FONT
    constexpr const char* face = "Liberation Sans Bold";
#else
    constexpr const char* face = "ProggyClean";
#endif
    static bool custom = true;
    static float size = 32.f;
    static constexpr ImU32 mint = IM_COL32(105,225,199,255);

    void OnInitialize()
    {
#ifdef BGH_STUDIO_FONT
        Fonts::Embedded("Headline", StudioFont, sizeof StudioFont);
#else
        Fonts::Bitmap("Headline");
#endif
#if USE_NOVA_UI
        auto& window = MenuWindow();
        window.Bar.Title = "Type Studio";
        window.Bar.ShowIcon = true;
        window.Bar.ApplicationIcon = Icons::Image(Icons::Type,mint);
        window.Bar.ShowMinimize = true;
        window.AnimateWindow = true;
#endif
    }
    void OnShutdown() {}
    void OnRender() {}

    void OnMenu()
    {
        const bool available = Fonts::Find("Headline") != nullptr;
        const bool headline = available && custom;
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(mint), "%s   /   %.0f px",
                           headline ? face : "Default font",size);
        {
            Fonts::Scope scope(headline ? "Headline" : "",size);
            ImGui::TextUnformatted("Hello, Nova!");
        }
        ImGui::Separator();
        constexpr Icons::Painter icons[] = {Icons::Home,Icons::Search,Icons::Grid,Icons::Sliders,
            Icons::Pulse,Icons::Play,Icons::Pause,Icons::Check,Icons::Plus,Icons::Minus,Icons::Cross,Icons::Type};
        const char* labels[] = {"Home","Search","Grid","Sliders","Pulse","Play","Pause","Check",
                                "Plus","Minus","Cross","Type"};
        const float dpi = ImGui::GetStyle().FontScaleDpi;
        const float width = ImGui::GetContentRegionAvail().x;
        const int count = std::clamp(int((width+11*dpi)/(33*dpi)),1,12);
        for (int i=0;i<12;++i)
        {
            if (i%count) ImGui::SameLine(0,11*dpi);
            Icons::Show(icons[i],22,i==4 ? mint : Colors::White);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",labels[i]);
        }
        ImGui::Separator();
#if USE_NOVA_UI
        Nova::SliderOptions slider;
        slider.Format = "%.0f";
        slider.Step = 1.f;
        Nova::SliderFloat("Size",&size,18.f,42.f,slider,GetNovaTheme());
        Nova::ButtonOptions button;
        button.Image = Icons::Image(Icons::Type,mint);
        button.Enabled = available;
        if (Nova::Button(headline ? "Default font" : "Custom font",button,GetNovaTheme())) custom = !custom;
        ImGui::SameLine();
        button.Image = Icons::Image(Icons::Check,mint);
        button.Enabled = true;
        if (Nova::Button("Reset",button,GetNovaTheme())) { size=32; custom=true; }
#else
        ImGui::SliderFloat("Size",&size,18,42,"%.0f");
        if (available) ImGui::Checkbox("Custom font",&custom);
        if (ImGui::Button("Reset")) { size=32; custom=true; }
#endif
    }
}
#endif
