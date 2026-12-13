#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
#if USE_NOVA_UI
    static int page = 0;
    static float low = 15, high = 85, speed = 42, gain = 78, mix = 38, phase = 0;
    static bool live = true, expanded = true;
    static void Reset()
    {
        low=15; high=85; speed=42; gain=78; mix=38; phase=0; live=true;
    }
#endif
    void OnInitialize()
    {
#if USE_NOVA_UI
        auto& window = MenuWindow();
        window.Bar.Title = "Widget Playground";
        window.Bar.ShowMinimize = window.Bar.ShowIcon = true;
        window.Bar.ApplicationIcon = Icons::Image(Icons::Grid,Colors::Rgb(111,222,199));
        Nova::Theme t;
        t.Accent = ImColor(43,135,125);
        t.ItemSpacing = {10,10};
        Nova::SetTheme(t);
#endif
    }
    void OnShutdown() {}
    void OnRender() {}
    void OnMenu()
    {
#if USE_NOVA_UI
        const auto& t=GetNovaTheme();
        const char* tabs[]={"Signal","Mixer","Status"};
        Nova::Segmented("##pages",tabs,3,&page,t);
        if (live && UIAnimationsEnabled())
            phase=std::fmod(phase+ImGui::GetIO().DeltaTime*(.6f+speed*.06f),6.2831853f);
        float values[160];
        for (int i=0;i<160;++i)
        {
            float x=i*.108f+phase;
            float wave=(1-mix*.01f)*std::sin(x)+mix*.01f*std::cos(3*x);
            values[i]=(low+high)*.5f+(high-low)*.005f*gain*wave;
        }
        if (page==0)
        {
            Nova::MiniGraph("##signal",values,160,0,100,78,t);
            if (Nova::BeginContextMenu("graph-actions",t))
            {
                if (ImGui::MenuItem(live?"Pause":"Resume")) live=!live;
                if (ImGui::MenuItem("Reset signal")) Reset();
                Nova::EndContextMenu();
            }
            Nova::RangeSlider("Amplitude",&low,&high,0,100,t);
            Nova::Checkbox("Live",&live,t);
            ImGui::SameLine();
            ImGui::TextColored(t.Muted,"Right-click graph for options");
        }
        else if (page==1)
        {
            Nova::MiniGraph("##mix",values,160,0,100,48,t);
            Nova::Knob("Speed",&speed,0,100,78,t);
            Nova::SameLine(24,t);
            Nova::VerticalSlider("Gain",&gain,0,100,78,t);
            Nova::SameLine(18,t);
            Nova::VerticalSlider("Mix",&mix,0,100,78,t);
            Nova::SameLine(24,t);
            if (Nova::Button("Reset",{},t)) Reset();
            ImGui::TextColored(t.Muted,"Drag up or down to adjust");
        }
        else
        {
            if (Nova::BeginCollapsibleCard("Signal status",&expanded,98,t))
            {
                Nova::Badge(live?"LIVE":"PAUSED",live?ImVec4(.4f,.91f,.75f,1):t.Muted,t);
                ImGui::SameLine();
                Nova::Badge("160 samples",t.Text,t);
                ImGui::SameLine();
                Nova::Loading(Nova::Indicator::Spinner,22,t);
                ImGui::SameLine();
                Nova::Loading(Nova::Indicator::Dots,22,t);
                Nova::Checkbox("Live signal",&live,t);
                Nova::EndCollapsibleCard();
            }
            bool animate=UIAnimationsEnabled();
            if (Nova::Checkbox("Animations",&animate,t)) SetAnimations(animate);
        }
#else
        ImGui::TextWrapped("Enable USE_NOVA_UI for the Widget Playground.");
#endif
    }
}
#endif
