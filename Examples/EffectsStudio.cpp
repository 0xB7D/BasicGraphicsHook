#include "UI/Effects.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    namespace
    {
        struct Options
        {
            bool glow=false, shadow=false, gradient=false, dashed=false, pulse=false, march=false;
        };
        Options active;
        Animation::Timeline clockFX{1.6,Animation::Loop::Repeat};

        void Preview()
        {
            const float s=ImGui::GetStyle().FontScaleDpi;
            const float w=(std::max)(1.f,ImGui::GetContentRegionAvail().x);
            ImGui::Dummy({w,96*s});
            if (!ImGui::IsItemVisible()) return;
            auto* d=ImGui::GetWindowDrawList();
            const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
            auto color=[](int r,int g,int blue,int alpha=255){
                return ImGui::GetColorU32(Colors::Rgba(r,g,blue,alpha));
            };
            const auto mint=color(96,235,195);
            const ImVec2 p{a.x+18*s,a.y+14*s}, q{b.x-18*s,b.y-18*s};
            if (q.x-p.x<120*s) return;
            const ImVec2 source{p.x+34*s,p.y+32*s}, end{q.x-34*s,source.y};
            const ImVec2 startLine{source.x+14*s,source.y},endLine{end.x-14*s,end.y};
            Effects::Canvas fx(d);
            d->PushClipRect(a,b,true);
            if (active.shadow) fx.SoftShadow(p,q,color(0,0,0,215),14*s,{0,5*s},12*s);
            d->AddRectFilled(p,q,color(31,39,58),12*s);
            if (active.gradient)
                fx.RadialGradient(end,31*s,color(164,117,252,235),color(93,92,228,0));
            if (active.glow)
            {
                fx.Glow(source,32*s,color(72,244,191,195));
                fx.GlowLine(startLine,endLine,color(77,226,194,122),9*s,2*s);
            }
            if (active.march)
                fx.MarchingLine(startLine,endLine,mint,clockFX.Progress()*4,9*s,6*s,2*s);
            else if (active.dashed)
                fx.DashedLine(startLine,endLine,mint,9*s,6*s,2*s);
            else d->AddLine(startLine,endLine,mint,2*s);
            if (active.pulse) fx.PulseRing(source,30*s,mint,clockFX.Progress(),2*s);
            d->AddCircleFilled(source,7*s,mint);
            d->AddCircleFilled(end,7*s,color(194,168,255));
            d->PopClipRect();
        }
    }

    void OnInitialize()
    {
        active={};
        clockFX.Pause();
        clockFX.Seek(0);
#if USE_NOVA_UI
        MenuWindow().Bar.Title="Effects Studio";
        MenuWindow().Bar.ShowMinimize=true;
#endif
    }
    void OnShutdown() {}
    void OnRender() {}
    void OnMenu()
    {
        if ((active.pulse || active.march) && UIAnimationsEnabled())
        {
            if (!clockFX.Playing()) clockFX.Play();
            Animation::Update(clockFX);
        }
        else clockFX.Pause();
        Preview();
        if (ImGui::BeginTable("##options",2,ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_NoSavedSettings))
        {
            auto toggle=[](const char* label,bool& option) {
                ImGui::TableNextColumn();
#if USE_NOVA_UI
                return Nova::Checkbox(label,&option,GetNovaTheme());
#else
                return ImGui::Checkbox(label,&option);
#endif
            };
            toggle("Glow",active.glow);
            toggle("Soft shadow",active.shadow);
            toggle("Radial gradient",active.gradient);
            if (toggle("Dashed line",active.dashed) && active.dashed) active.march=false;
            toggle("Pulse ring",active.pulse);
            if (toggle("Moving dashes",active.march) && active.march) active.dashed=false;
            ImGui::EndTable();
        }
        if (ImGui::Button("All off"))
        {
            active={};
            clockFX.Pause();
            clockFX.Seek(0);
        }
    }
}
#endif
