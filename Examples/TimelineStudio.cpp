#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    namespace
    {
        namespace Anim = GraphicsHooks::Animation;
        struct Sequence
        {
            Anim::VectorTrack position{ImVec2(0,.65f)};
            Anim::ScalarTrack radius{7.f};
            Anim::ColorTrack tint{ImVec4(.37f,.89f,.78f,1)};
            Anim::Timeline clock{0,Anim::Loop::PingPong};
            int mode=2;
            float rate=1.f;

            Sequence()
            {
                position.Delay(.25).Then(.85,{.32f,.16f}).Then(.8,{.67f,.83f})
                        .Delay(.35).Then(.85,{1,.3f},Anim::Curve::OutCubic);
                radius.Then(.25,12.f).At(1.1,7.f).At(1.9,14.f).Delay(.35).At(3.1,8.f);
                tint.At(1.1,{.44f,.67f,1.f,1}).At(1.9,{.81f,.54f,1.f,1})
                    .Delay(.35).At(3.1,{1.f,.72f,.39f,1});
                clock.Fit(position,radius,tint);
                clock.Restart();
            }
        };
        Sequence& Scene()
        {
            static Sequence scene;
            return scene;
        }

        void Preview(const Sequence& s)
        {
            const float scale=ImGui::GetStyle().FontScaleDpi;
            const float width=(std::max)(1.f,ImGui::GetContentRegionAvail().x);
            ImGui::Dummy({width,82*scale});
            if (!ImGui::IsItemVisible()) return;
            auto* d=ImGui::GetWindowDrawList();
            const auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
            auto point=[&](double time) {
                auto p=s.position.Sample(time);
                return ImVec2(a.x+20*scale+p.x*(width-40*scale),a.y+(19+44*p.y)*scale);
            };
            d->PushClipRect(a,b,true);
            d->AddRectFilled(a,b,ImGui::GetColorU32(ImVec4(.07f,.09f,.14f,1)),9*scale);
            auto last=point(0);
            for (int i=1;i<=90;++i)
            {
                double time=s.clock.Duration()*i/90.0;
                auto next=point(time);
                auto c=s.tint.Sample(time);
                c.w=time<=s.clock.Time() ? .72f : .19f;
                d->AddLine(last,next,ImGui::GetColorU32(c),2*scale);
                last=next;
            }
            const auto center=point(s.clock.Time());
            const float r=s.clock.Sample(s.radius)*scale;
            auto color=s.clock.Sample(s.tint);
            d->AddCircleFilled(center,r,ImGui::GetColorU32(color));
            color.w=.15f;
            d->AddCircleFilled(center,r+6*scale,ImGui::GetColorU32(color));
            d->PopClipRect();
        }
    }

    void OnInitialize()
    {
#if USE_NOVA_UI
        auto& bar=MenuWindow().Bar;
        bar.Title="Timeline Studio";
        bar.ShowMinimize=bar.ShowIcon=true;
        bar.ApplicationIcon=Icons::Image(Icons::Pulse,Colors::Rgb(95,227,199));
#endif
        Scene().clock.Restart();
    }
    void OnShutdown() {}
    void OnRender() { Animation::Update(Scene().clock); }

    void OnMenu()
    {
        auto& s=Scene();
        auto& clock=s.clock;
        Preview(s);
        float time=static_cast<float>(clock.Time());
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##seek",&time,0.f,static_cast<float>(clock.Duration()),"%.2f s",
                              ImGuiSliderFlags_AlwaysClamp))
        {
            clock.Pause();
            clock.Seek(time);
        }
        if (ImGui::Button(clock.Playing() ? "Pause###play" : "Play###play"))
        {
            if (clock.Playing()) clock.Pause();
            else clock.Play();
        }
        ImGui::SameLine();
        if (ImGui::Button("Reverse")) { clock.Reverse(); clock.Play(); }
        ImGui::SameLine();
        if (ImGui::Button("Restart")) clock.Restart();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x*.47f);
        if (ImGui::Combo("##loop",&s.mode,"Once\0Repeat\0Ping-pong\0"))
            clock.SetLoop(static_cast<Anim::Loop>(s.mode));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1);
        if (ImGui::SliderFloat("##speed",&s.rate,.25f,3.f,"Speed %.2fx",ImGuiSliderFlags_AlwaysClamp))
            clock.SetSpeed(s.rate);
        if (!UIAnimationsEnabled()) ImGui::TextDisabled("Animations off. Drag to preview.");
        else ImGui::TextDisabled("%s   %.2f / %.2f s",clock.Playing() ?
            (clock.Backward() ? "Backward" : "Forward") : "Paused",clock.Time(),clock.Duration());
    }
}
#endif
