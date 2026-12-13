#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    static bool background = true, foreground = true, paused = false;
    static float phaseTime = 0;
    static Animation::Scalar strength{1.f};
    void OnInitialize()
    {
#if USE_NOVA_UI
        MenuWindow().Bar.ShowMinimize = true;
        MenuWindow().AnimateWindow = true;
        Nova::Theme theme;
        theme.Animations.PanelMinimize = .28f;
        theme.Animations.PanelRestore = .32f;
        theme.Animations.PanelCurve = Nova::Easing::EaseInOutCubic;
        Nova::SetTheme(theme);
        MenuWindow().Bar.Title = "Signal monitor";
#endif
    }
    void OnShutdown() {}
    void OnMenu()
    {
#if USE_NOVA_UI
        Nova::ToggleOptions row;
        row.AlignRight = true;
        const auto& theme = GetNovaTheme();
        Nova::Toggle("Background waves", &background, row, theme);
        Nova::Toggle("Foreground labels", &foreground, row, theme);
        Nova::Toggle("Pause signal", &paused, row, theme);
#else
        ImGui::Checkbox("Background waves", &background);
        ImGui::Checkbox("Foreground labels", &foreground);
        ImGui::Checkbox("Pause signal", &paused);
#endif
        ImGui::Separator();
        ImGui::TextWrapped("Press Insert to hide or restore these controls. The signal stays visible.");
    }
    void OnRender()
    {
        using namespace Colors;
        if (!paused) phaseTime = std::fmod(phaseTime + ImGui::GetIO().DeltaTime*2.f, 6.2831853f);
        const auto screen = ImGui::GetIO().DisplaySize;
        const float scale = ImGui::GetStyle().FontScaleDpi;
        const float dx = (std::max)(0.f,screen.x/scale - 640.f);
        const float dy = dx < 490.f ? (std::clamp)(screen.y/scale - 304.f,0.f,376.f) : 0.f;
        auto at = [=](float x,float y){ return ImVec2(x+dx,y+dy); };
        const auto mint = Rgb(76,231,193);
        const auto muted = Rgb(154,176,208);
        const float gain = Animation::Update(strength, paused ? .35f : 1.f, .25f);
        if (background)
        {
            auto bg = Draw::Background(Draw::Units::Logical);
            bg.Gradient(at(32,32),at(608,272),Rgb(19,34,57),Rgb(20,23,42),false,18);
            bg.Rect(at(32,32),at(608,272),Rgb(54,73,102),1,18);
            bg.Clip(at(56,108),at(584,228),[&] {
                for (int x=56;x<=584;x+=33) bg.Line(at(float(x),108),at(float(x),228),Rgba(135,169,220,30));
                for (int y=108;y<=228;y+=30) bg.Line(at(56,float(y)),at(584,float(y)),Rgba(135,169,220,30));
                for (int i=0;i<2;++i)
                {
                    ImVec2 wave[281];
                    for (int j=0;j<281;++j)
                    {
                        const float phase = j*.075f + phaseTime + i*1.6f;
                        wave[j] = at(40.f+j*2,168.f + gain*(26+17*std::sin(j*.034f))*std::sin(phase));
                    }
                    bg.Polyline(wave,i ? mint : Rgb(123,135,255),2.5f);
                }
            });
        }
        if (foreground)
        {
            auto fg = Draw::Foreground(Draw::Units::Logical);
            fg.FilledCircle(at(64,71),5,mint);
            fg.Circle(at(64,71),10,Rgba(76,231,193,85),2);
            fg.Text(at(88,63),"Signal monitor",White);
            fg.FilledRect(at(495,54),at(584,87),Rgba(76,231,193,28),16);
            Draw::TextStyle center;
            center.Anchor = {.5f,.5f};
            fg.Text(at(540,71),paused ? "PAUSED" : "LIVE",mint,center);
            fg.Text(at(56,237),"0 ms",muted);
            fg.Text(at(531,237),"500 ms",muted);
        }
    }
}
#endif
