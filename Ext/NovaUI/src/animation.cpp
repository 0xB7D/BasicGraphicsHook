#include "detail.hpp"

namespace Nova
{
    static float Unit(float v)
    {
        return std::isfinite(v) ? ImClamp(v,0.0f,1.0f) : 0.0f;
    }

    float Ease(float progress, Easing curve)
    {
        const float x=Unit(progress);
        switch (curve)
        {
        case Easing::EaseOutCubic:
        {
            const float r=1-x;
            return 1-r*r*r;
        }
        case Easing::EaseInOutCubic:
        {
            if (x<.5f) return 4*x*x*x;
            const float r=2-2*x;
            return 1-r*r*r*.5f;
        }
        default: return x;
        }
    }

    void Tween::Reset(float value)
    {
        Value=From=Target=value;
        Elapsed=0;
    }

    float Tween::Advance(float target, float deltaSeconds, float duration, Easing curve)
    {
        if (!std::isfinite(target)) return Value;
        if (!(duration>0) || !std::isfinite(duration))
        {
            Reset(target);
            return Value;
        }
        if (target!=Target)
        {
            From=Value;
            Target=target;
            Elapsed=0;
        }
        if (Value==Target)
            return Value;
        const float dt=std::isfinite(deltaSeconds)?ImMax(0.0f,deltaSeconds):0.0f;
        Elapsed=ImMin(duration,Elapsed+dt);
        Value=Elapsed>=duration-1e-6f?Target:ImLerp(From,Target,Ease(Elapsed/duration,curve));
        return Value;
    }

    bool AnimationsEnabled(const Theme& theme)
    {
        return theme.Animations.Enabled && theme.AnimationSeconds!=0.0f;
    }

    void PresentationAnimation::Start(const Theme& theme)
    {
        Options=theme.Animations.Startup;
        Closing=false;
        Duration=Options.Duration;
        const bool visualEffect=Options.Fade || (std::isfinite(Options.InitialScale) && Options.InitialScale<1.0f);
        const bool enabled=AnimationsEnabled(theme) && Options.Enabled && visualEffect &&
            std::isfinite(Duration) && Duration>0;
        Progress.Reset(enabled?0.0f:1.0f);
        if (!enabled) Duration=0;
    }

    bool PresentationAnimation::BeginClose(const Theme& theme)
    {
        const auto& settings=theme.Animations.Startup;
        const bool visualEffect=settings.Fade || (std::isfinite(settings.InitialScale) && settings.InitialScale<1.0f);
        if (!AnimationsEnabled(theme) || !settings.ReverseOnClose || !visualEffect ||
            !(settings.CloseDuration>0) || !std::isfinite(settings.CloseDuration))
            return false;
        if (Closing) return IsRunning();
        Options=theme.Animations.Startup;
        Closing=true;
        Duration=Options.CloseDuration;
        Progress.Reset(Progress.Value);
        return IsRunning();
    }

    PresentationFrame PresentationAnimation::Sample() const
    {
        const float v=Unit(Progress.Value);
        const float initial=std::isfinite(Options.InitialScale)?ImClamp(Options.InitialScale,.01f,1.0f):1.0f;
        return PresentationFrame{Options.Fade?v:1.0f,ImLerp(initial,1.0f,v),!IsRunning()};
    }

    PresentationFrame PresentationAnimation::Tick(float deltaSeconds)
    {
        Progress.Advance(Closing?0.0f:1.0f,deltaSeconds,Duration,Options.Curve);
        return Sample();
    }

    void PresentationAnimation::Finish()
    {
        Progress.Reset(Closing?0.0f:1.0f);
    }

    bool PresentationAnimation::IsRunning() const
    {
        return Progress.Value!=(Closing?0.0f:1.0f);
    }

    static PanelFrame NormalizePanel(const PanelFrame& frame)
    {
        PanelFrame result=frame;
        result.Position.x=std::isfinite(result.Position.x)?result.Position.x:0.0f;
        result.Position.y=std::isfinite(result.Position.y)?result.Position.y:0.0f;
        result.Size.x=std::isfinite(result.Size.x)?ImMax(1.0f,result.Size.x):1.0f;
        result.Size.y=std::isfinite(result.Size.y)?ImMax(1.0f,result.Size.y):1.0f;
        result.Opacity=Unit(result.Opacity);
        result.Finished=true;
        return result;
    }

    void PanelAnimation::Reset(const PanelFrame& initial)
    {
        From=To=NormalizePanel(initial);
        Progress.Reset(1.0f);
    }

    void PanelAnimation::TransitionTo(const PanelFrame& destination, PanelTransitionKind kind,
                                      const Theme& theme)
    {
        From=Sample();
        To=NormalizePanel(destination);
        switch(kind)
        {
        case PanelTransitionKind::Minimize: Duration=theme.Animations.PanelMinimize; break;
        case PanelTransitionKind::Maximize: Duration=theme.Animations.PanelMaximize; break;
        case PanelTransitionKind::Restore: Duration=theme.Animations.PanelRestore; break;
        case PanelTransitionKind::Close: Duration=theme.Animations.PanelClose; break;
        }
        if (!AnimationsEnabled(theme) || !(Duration>0) || !std::isfinite(Duration))
            Duration=0;
        else if (theme.AnimationSeconds>0)
            Duration=theme.AnimationSeconds;
        Curve=theme.Animations.PanelCurve;
        Progress.Reset(Duration>0?0.0f:1.0f);
    }

    PanelFrame PanelAnimation::Tick(float deltaSeconds)
    {
        Progress.Advance(1.0f,deltaSeconds,Duration,Curve);
        return Sample();
    }

    PanelFrame PanelAnimation::Sample() const
    {
        const float x=Unit(Progress.Value);
        return PanelFrame{ImLerp(From.Position,To.Position,x),ImLerp(From.Size,To.Size,x),
                          ImLerp(From.Opacity,To.Opacity,x),!IsRunning()};
    }

    void PanelAnimation::Finish()
    {
        Progress.Reset(1.0f);
    }

    void ApplyPresentation(ImDrawData* data, const PresentationFrame& frame)
    {
        if (!data || !data->Valid) return;
        const float opacity=Unit(frame.Opacity);
        const float scale=std::isfinite(frame.Scale)?ImClamp(frame.Scale,.01f,1.0f):1.0f;
        if (opacity==1.0f && scale==1.0f) return;
        const ImVec2 center=data->DisplayPos+data->DisplaySize*.5f;
        for (int i=0;i<data->CmdListsCount;++i)
        {
            ImDrawList* list=data->CmdLists[i];
            for (ImDrawVert& vertex:list->VtxBuffer)
            {
                vertex.pos=center+(vertex.pos-center)*scale;
                const unsigned int alpha=(vertex.col>>IM_COL32_A_SHIFT)&255u;
                const ImU32 a=static_cast<ImU32>(alpha*opacity+.5f);
                vertex.col=(vertex.col&~IM_COL32_A_MASK)|(a<<IM_COL32_A_SHIFT);
            }
            for (ImDrawCmd& cmd:list->CmdBuffer)
            {
                cmd.ClipRect.x=center.x+(cmd.ClipRect.x-center.x)*scale;
                cmd.ClipRect.y=center.y+(cmd.ClipRect.y-center.y)*scale;
                cmd.ClipRect.z=center.x+(cmd.ClipRect.z-center.x)*scale;
                cmd.ClipRect.w=center.y+(cmd.ClipRect.w-center.y)*scale;
            }
        }
    }

    float TabContentAlpha(const char* id, int selected, const Theme& theme)
    {
        using namespace Detail;
        const ImGuiID key=ImGui::GetID(id);
        auto* storage=ImGui::GetStateStorage();
        const ImGuiID page=ImHashStr("content-page",0,key);
        const int previous=storage->GetInt(page,selected);
        storage->SetInt(page,selected);
        if (previous!=selected)
            ResetAnimation(key,"content-alpha",0.0f);
        return Animate(key,"content-alpha",1.0f,theme,theme.Animations.TabContent,
                       theme.Animations.ContentCurve);
    }

    void BeginTabContent(const char* id, int selected, const Theme& theme)
    {
        const float alpha=TabContentAlpha(id,selected,theme);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*alpha);
    }

    void EndTabContent()
    {
        ImGui::PopStyleVar();
    }
}
