#include "detail.hpp"

namespace Nova
{
    using namespace Detail;

    bool TitleBarResult::ContainsDragPoint(ImVec2 point) const
    {
        return point.x >= DragMin.x && point.x < DragMax.x &&
               point.y >= DragMin.y && point.y < DragMax.y;
    }

    TitleBarResult TitleBar(const char* id, const TitleBarConfig& c, const Theme& t)
    {
        TitleBarResult result;
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems)
            return result;
        ImGui::PushID(id);
        const float width = ImMax(1.0f, ImGui::GetContentRegionAvail().x);
        const float h = Px(ImMax(20.0f, c.Height), t);
        const float pad = Px(ImMax(0.0f, c.Padding), t);
        const float gap = Px(ImMax(0.0f, c.ButtonSpacing), t);
        const float diameter = ImMin(Px(ImMax(4.0f, c.ButtonDiameter), t), h - 4.0f);
        const auto pos = window->DC.CursorPos;
        const ImRect bar(pos, pos + ImVec2(width, h));
        result.Min = bar.Min;
        result.Max = bar.Max;
        result.DragMin = bar.Min;
        result.DragMax = bar.Max;
        ImGui::ItemSize(bar);
        if (!ImGui::ItemAdd(bar, 0))
        {
            ImGui::PopID();
            return result;
        }
        auto* d = window->DrawList;
        if (Slate(t))
        {
            d->AddRectFilled(bar.Min,bar.Max,Color(t.TitleBar));
            d->AddLine({bar.Min.x,bar.Max.y-1},{bar.Max.x,bar.Max.y-1},Color(t.Surface));
        }
        else if (Ember(t))
        {
            d->AddRectFilled(bar.Min,bar.Max,Color(t.TitleBar));
            d->AddLine({bar.Min.x,bar.Max.y-1},{bar.Max.x,bar.Max.y-1},Color(t.Border));
            d->AddRectFilled({bar.Min.x,bar.Min.y},{bar.Max.x,bar.Min.y+Px(2,t)},Color(Mix(t.Border,t.Accent,.72f)));
        }
        else if (Vanguard(t))
        {
            d->AddRectFilled(bar.Min,bar.Max,Color(t.TitleBar));
            d->AddLine({bar.Min.x,bar.Max.y-1},{bar.Max.x,bar.Max.y-1},Color(t.Border));
            d->AddLine({bar.Min.x,bar.Max.y-1},{bar.Min.x+ImMin(width,Px(120,t)),bar.Max.y-1},Color(t.Accent),Px(2,t));
        }
        else if (!Orbit(t))
        {
            d->AddRectFilled(bar.Min, bar.Max, Color(t.TitleBar), c.TopRounding, c.Minimized && ImGui::GetWindowHeight() <= h+4 ? ImDrawFlags_RoundCornersAll : ImDrawFlags_RoundCornersTop);
            if (!c.Minimized) d->AddLine(ImVec2(bar.Min.x, bar.Max.y - 1), ImVec2(bar.Max.x, bar.Max.y - 1), Color(t.Border));
        }
        struct Control { const char* Id; bool Visible; ImVec4 Col; WindowAction Action; };
        const Control controls[] = {
            {"Minimize", c.ShowMinimize, c.MinimizeColor, WindowAction::Minimize},
            {"Maximize / restore", c.ShowMaximize, c.MaximizeColor, WindowAction::MaximizeRestore},
            {"Close", c.ShowClose, c.CloseColor, WindowAction::Close}
        };
        for (const auto& control : controls)
            if (control.Visible) ++result.VisibleControls;
        const float slot = result.VisibleControls ? ImMin(diameter + gap, ImMax(1.0f,(width-pad)/result.VisibleControls)) : 0.0f;
        const float controlsWidth = result.VisibleControls * slot;
        const float left = ImMax(bar.Min.x, bar.Max.x - pad - controlsWidth);
        result.DragMax.x = result.VisibleControls ? left : bar.Max.x;
        if (Orbit(t) && !Vanguard(t) && !Mono(t) && !Ember(t) && !Slate(t) && result.VisibleControls)
        {
            ImRect capsule({left,bar.Min.y+Px(5,t)},{bar.Max.x-pad,bar.Max.y-Px(5,t)});
            FloatingFrame(d,capsule,t.TitleBar,t,Pill(capsule),.2f);
        }
        float x = left;
        for (const auto& control : controls)
        {
            if (!control.Visible)
                continue;
            const ImRect hit(ImVec2(x, bar.Min.y), ImVec2(ImMin(x + slot, bar.Max.x), bar.Max.y));
            const ImGuiID buttonId = window->GetID(control.Id);
            if (hit.GetWidth() > 0 && ImGui::ItemAdd(hit, buttonId))
            {
                bool hover = false, held = false;
                if (ImGui::ButtonBehavior(hit, buttonId, &hover, &held))
                    result.Action = control.Action;
                ImVec2 center = hit.GetCenter();
                const float hoverAmount = Animate(buttonId,"hover",hover?1.0f:0.0f,t,t.Animations.WindowControlHover);
                const float pressAmount = Animate(buttonId,"press",held?1.0f:0.0f,t,t.Animations.WindowControlPress);
                const float radius = ImMin(diameter,hit.GetWidth())*.5f*(1.0f-.12f*pressAmount);
                const ImVec4 fill = Mix(Mix(control.Col,t.Handle,hoverAmount*.16f),t.Pressed,pressAmount*.18f);
                if (Orbit(t))
                {
                    if(hoverAmount>.001f)
                    {
                        auto c=Color(Mix(t.Hover,control.Col,hoverAmount*.22f));
                        if(Vanguard(t)||Mono(t)||Ember(t)||Slate(t)) d->AddRectFilled(hit.Min+ImVec2(1,Px(5,t)),hit.Max-ImVec2(1,Px(5,t)),c,Px(2,t));
                        else d->AddCircleFilled(center,radius+Px(3,t),c);
                    }
                }
                else d->AddCircleFilled(center,radius,Color(fill));
                ImGui::RenderNavCursor(hit, buttonId);
                if (Orbit(t) || c.ShowSymbols || (c.ShowSymbolsOnHover && hover))
                {
                    const auto ink = Color(Orbit(t)?Mix(t.Muted,control.Col,hoverAmount):ImVec4(.065f,.07f,.09f,.95f));
                    const float arm = radius*.46f;
                    const float stroke = ImMax(1.f,Px(1.4f,t));
                    if (control.Action == WindowAction::Close)
                    {
                        d->AddLine(center-ImVec2(arm,arm),center+ImVec2(arm,arm),ink,stroke);
                        d->AddLine(center-ImVec2(arm,-arm),center+ImVec2(arm,-arm),ink,stroke);
                    }
                    else if (Orbit(t) && control.Action==WindowAction::MaximizeRestore)
                    {
                        if (c.Maximized)
                            d->AddRect(center-ImVec2(arm*.55f,arm*1.3f),center+ImVec2(arm*1.3f,arm*.55f),ink,1,0,stroke);
                        d->AddRect(center-ImVec2(arm,arm),center+ImVec2(arm,arm),ink,1,0,stroke);
                    }
                    else
                    {
                        d->AddLine(center-ImVec2(arm,0),center+ImVec2(arm,0),ink,stroke);
                        if (control.Action == WindowAction::Minimize ? c.Minimized : !c.Maximized)
                            d->AddLine(center-ImVec2(0,arm),center+ImVec2(0,arm),ink,stroke);
                    }
                }
                if (hover)
                    ImGui::SetItemTooltip("%s", control.Action == WindowAction::Minimize && c.Minimized
                        ? "Restore" : control.Id);
            }
            x += slot;
        }
        float titleLeft = bar.Min.x + pad;
        const float titleRight = result.DragMax.x - pad;
        if (c.ShowIcon)
        {
            float size = ImMin(Px(ImMax(1.0f, c.IconSize), t), h - 4);
            ImVec2 p(titleLeft, bar.GetCenter().y - size * 0.5f);
            if (p.x + size <= titleRight)
            {
                if (c.ApplicationIcon)
                    DrawIcon(d, c.ApplicationIcon, p, size);
                else // simple built-in Nova diamond mark; custom textures are optional
                {
                    ImVec2 mid = p + ImVec2(size * 0.5f, size * 0.5f);
                    d->AddQuad(mid - ImVec2(0, size * .45f), mid + ImVec2(size * .45f, 0),
                               mid + ImVec2(0, size * .45f), mid - ImVec2(size * .45f, 0), Color(t.Muted), Px(1.4f,t));
                    d->AddCircleFilled(mid, size * .12f, Color(t.Accent));
                }
                titleLeft += size + Px(8, t);
            }
        }
        if (c.CenterTitle)
        {
            // Symmetric clipping maintains the true window center even with asymmetric controls.
            const float center = bar.GetCenter().x;
            const float half = ImMax(0.0f, ImMin(center - titleLeft, titleRight - center));
            Label(d, ImRect(ImVec2(center - half, bar.Min.y), ImVec2(center + half, bar.Max.y)), c.Title, t.Text, ImVec2(.5f,.5f));
        }
        else
            Label(d, ImRect(ImVec2(titleLeft, bar.Min.y), ImVec2(titleRight, bar.Max.y)), c.Title, t.Text, ImVec2(0,.5f));
        ImGui::PopID();
        return result;
    }
}
