#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    static bool background = true, foreground = true;
    void OnInitialize()
    {
#if USE_NOVA_UI
        MenuWindow().Bar.ShowMinimize = true;
#endif
    }
    void OnShutdown() {}
    void OnMenu()
    {
        ImGui::Checkbox("Background", &background);
        ImGui::Checkbox("Foreground", &foreground);
        ImGui::TextWrapped("Hide the menu to see the drawing by itself.");
    }
    void OnRender()
    {
        using namespace Colors;
        const auto mint = Rgb(76,231,193);
        const auto muted = Rgb(154,176,208);
        if (background)
        {
            auto bg = Draw::Background(Draw::Units::Logical);
            bg.Gradient({32,32},{608,272},Rgb(19,34,57),Rgb(20,23,42),false,18);
            bg.Rect({32,32},{608,272},Rgb(54,73,102),1,18);
            bg.Clip({56,108},{584,228},[&] {
                for (int x=56;x<=584;x+=33) bg.Line({float(x),108},{float(x),228},Rgba(135,169,220,30));
                for (int y=108;y<=228;y+=30) bg.Line({56,float(y)},{584,float(y)},Rgba(135,169,220,30));
                for (int i=0;i<2;++i)
                {
                    ImVec2 wave[281];
                    for (int j=0;j<281;++j)
                    {
                        const float phase = j*.075f + float(ImGui::GetTime())*2 + i*1.6f;
                        wave[j] = {40.f+j*2,168.f + (26+17*std::sin(j*.034f))*std::sin(phase)};
                    }
                    bg.Polyline(wave,i ? mint : Rgb(123,135,255),2.5f);
                }
            });
        }
        if (foreground)
        {
            auto fg = Draw::Foreground(Draw::Units::Logical);
            fg.FilledCircle({64,71},5,mint);
            fg.Circle({64,71},10,Rgba(76,231,193,85),2);
            fg.Text({88,63},"Signal monitor",White);
            fg.FilledRect({495,54},{584,87},Rgba(76,231,193,28),16);
            Draw::TextStyle center;
            center.Anchor = {.5f,.5f};
            fg.Text({540,71},"LIVE",mint,center);
            fg.Text({56,237},"0 ms",muted);
            fg.Text({531,237},"500 ms",muted);
        }
    }
}
#endif
