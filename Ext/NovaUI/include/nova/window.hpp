#pragma once
#include "nova.hpp"
#include <cmath>
#include <imgui_internal.h>

namespace Nova
{
    struct WindowOptions
    {
        TitleBarConfig Bar{};
        bool AnimateWindow = false;
        bool Shadow = false;
        float ShadowSpread = 14;
        ImVec4 ShadowColor{0,0,0,.4f};
    };
    struct WindowMotion
    {
        bool minimized = false;
        bool maximized = false;
        Nova::PanelFrame normal{};
        Nova::PanelAnimation transition;
        bool apply = false;

        Nova::PanelFrame Target(float barHeight) const
        {
            auto result = normal;
            const auto* vp = ImGui::GetMainViewport();
            if (maximized)
            {
                result.Position = vp->WorkPos;
                result.Size = vp->WorkSize;
            }
            if (minimized) result.Size.y = barHeight;
            result.Opacity = minimized ? 0.f : 1.f;
            result.Size.x = ImClamp(result.Size.x,1.f,ImMax(1.f,vp->WorkSize.x));
            result.Size.y = ImClamp(result.Size.y,1.f,ImMax(1.f,vp->WorkSize.y));
            result.Position.x = ImClamp(result.Position.x,vp->WorkPos.x,
                vp->WorkPos.x+ImMax(0.f,vp->WorkSize.x-result.Size.x));
            result.Position.y = ImClamp(result.Position.y,vp->WorkPos.y,
                vp->WorkPos.y+ImMax(0.f,vp->WorkSize.y-result.Size.y));
            return result;
        }

        void Change(Nova::WindowAction action, float barHeight, const WindowOptions& options, const Theme& theme = DefaultTheme())
        {
            if (action != Nova::WindowAction::Minimize && action != Nova::WindowAction::MaximizeRestore) return;
            Nova::PanelFrame current{ImGui::GetWindowPos(),ImGui::GetWindowSize()};
            if (!minimized && !maximized && !apply) normal = current;
            current.Opacity = transition.Sample().Opacity;
            auto kind = Nova::PanelTransitionKind::Restore;
            if (action == Nova::WindowAction::Minimize)
            {
                minimized = !minimized;
                if (minimized) kind = Nova::PanelTransitionKind::Minimize;
            }
            else
            {
                maximized = minimized || !maximized;
                minimized = false;
                if (maximized) kind = Nova::PanelTransitionKind::Maximize;
            }
            transition.Reset(current);
            transition.TransitionTo(Target(barHeight),kind,theme);
            if (!options.AnimateWindow || !AnimationsEnabled(theme)) transition.Finish();
            apply = true;
        }

        ImGuiWindowFlags Prepare(float barHeight, const WindowOptions& options, const Theme& theme = DefaultTheme())
        {
            if ((minimized && !options.Bar.ShowMinimize) || (maximized && !options.Bar.ShowMaximize))
            {
                minimized = maximized = false;
                transition.Reset(Target(barHeight));
                apply = true;
            }
            if (!apply && !minimized && !maximized)
                return 0;
            if (!options.AnimateWindow || !AnimationsEnabled(theme)) transition.Finish();
            auto next = Target(barHeight);
            if (transition.IsRunning())
            {
                const auto sample = transition.Tick(ImGui::GetIO().DeltaTime);
                if (!sample.Finished) next = sample;
            }
            if (next.Finished) apply = false;
            ImGui::SetNextWindowPos(next.Position);
            ImGui::SetNextWindowSize(next.Size);
            ImGui::SetNextWindowSizeConstraints({1,1},{FLT_MAX,FLT_MAX});
            return ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
        }
    };


    inline void DrawWindowShadow(const WindowOptions& options, float scale)
    {
        if (!options.Shadow || !std::isfinite(options.ShadowSpread) || options.ShadowSpread <= 0 || options.ShadowColor.w <= 0) return;
        auto* draw = ImGui::GetWindowDrawList();
        const auto start = ImGui::GetWindowPos();
        const auto size = ImGui::GetWindowSize();
        const float spread = ImClamp(options.ShadowSpread*scale,1.f,96.f);
        const int steps = ImMin(32,static_cast<int>(std::ceil(spread)));
        const float stroke = spread/steps;
        draw->PushClipRectFullScreen();
        for (int i=0; i<steps; ++i)
        {
            const float distance = (i+.5f)*stroke;
            const float weight = 1.f-distance/spread;
            auto color = options.ShadowColor;
            color.w *= weight*weight;
            draw->AddRect({start.x-distance,start.y-distance},
                {start.x+size.x+distance,start.y+size.y+distance},ImGui::GetColorU32(color),
                ImGui::GetStyle().WindowRounding+distance,stroke);
        }
        draw->PopClipRect();
    }

    inline void SmoothWheel(float seconds)
    {
        if (!std::isfinite(seconds) || seconds <= 0) return;
        auto* window = ImGui::GetCurrentWindow();
        auto* storage = ImGui::GetStateStorage();
        const ImGuiID targetKey = ImGui::GetID("##wheel-target");
        const ImGuiID sentKey = ImGui::GetID("##wheel-sent");
        const ImGuiID frameKey = ImGui::GetID("##wheel-frame");
        const float now = ImGui::GetScrollY();
        const auto& io = ImGui::GetIO();
        const int frame = ImGui::GetFrameCount();
        // Idle frames neither allocate scroll state nor compute easing.
        const bool continuing = storage->GetInt(frameKey,-2) == frame-1;
        if (!continuing && io.MouseWheel == 0) return;
        const bool interrupted = !continuing ||
            std::abs(storage->GetFloat(sentKey,now)-now)>1.1f || ImGui::IsMouseDown(0);
        float target = interrupted ? now : storage->GetFloat(targetKey,now);
        if (io.MouseWheel && !io.KeyCtrl && !io.KeyShift &&
            ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
        {
            // Let nested scrollable lists, including console history, own their wheel.
            auto* hovered = ImGui::GetCurrentContext()->HoveredWindow;
            while (hovered && hovered != window && hovered->ScrollMax.y <= 0)
                hovered = hovered->ParentWindow;
            if (hovered == window) target -= io.MouseWheel*ImGui::GetFontSize()*4.f;
        }
        target = ImClamp(target,0.f,ImGui::GetScrollMaxY());
        const float delta = target-now;
        if (std::abs(delta) < .5f) return;
        const float factor = 1.f-std::exp(-5.f*io.DeltaTime/seconds);
        const float next = std::abs(delta)<1.5f ? target :
            now+std::copysign(ImMin(std::abs(delta),ImMax(1.f,std::abs(delta)*factor)),delta);
        if (next != now) ImGui::SetScrollY(next);
        storage->SetFloat(targetKey,target);
        storage->SetFloat(sentKey,next);
        storage->SetInt(frameKey,frame);
    }
}
