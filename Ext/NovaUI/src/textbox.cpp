#include "detail.hpp"

namespace Nova
{
    using namespace Detail;

    bool TextBox(const char* label, char* buffer, std::size_t capacity, const TextBoxOptions& o, const Theme& t)
    {
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems || !buffer || capacity==0) return false;
        ImGui::BeginDisabled(!o.Enabled);
        ImGui::PushID(label);
        ImGui::BeginGroup();
        if (o.ShowLabel)
        {
            ImGui::PushStyleColor(ImGuiCol_Text,t.Text);
            ImGui::TextUnformatted(label,ImGui::FindRenderedTextEnd(label));
            ImGui::PopStyleColor();
        }
        const bool multiline = o.Mode==TextMode::MultiLine;
        const float width = ImMax(Px(40,t), o.Width>0?Px(o.Width,t):ImGui::GetContentRegionAvail().x);
        const float height = ImMax(ImGui::GetFontSize()+Px(12,t),o.Height>0?Px(o.Height,t):Px(multiline?100:34,t));
        const float iconSize = Px(16,t), slot = Px(29,t);
        const bool showIcon = bool(o.Image) && width>Px(95,t);
        const bool clear = o.ClearButton && !o.ReadOnly && !(o.Flags & ImGuiInputTextFlags_ReadOnly) && width>Px(95,t);
        const float left = showIcon && !o.IconOnRight ? slot : 0;
        const float right = (showIcon && o.IconOnRight ? slot : 0) + (clear ? slot : 0);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const ImRect outer(p,p+ImVec2(width,height));
        auto* d = w->DrawList;
        if (Mono(t)) d->AddRectFilled(outer.Min,outer.Max,Color(t.Surface),Px(t.Rounding,t));
        else if (Orbit(t)) FloatingFrame(d,outer,t.Surface,t,multiline?Px(t.Rounding,t):Pill(outer),0);
        else d->AddRectFilled(outer.Min,outer.Max,Color(t.Surface),Px(t.Rounding,t));
        bool changed = false;
        ImGui::SetCursorScreenPos(p+ImVec2(left,0));
        const float fieldW = ImMax(1.0f,width-left-right);
        ImGui::SetNextItemWidth(fieldW);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(Px(10,t),ImMax(0.0f,(height-ImGui::GetFontSize())/2)));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,Px(t.Rounding,t));
        const ImVec4 transparent(0,0,0,0);
        ImGui::PushStyleColor(ImGuiCol_FrameBg,transparent);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,transparent);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive,transparent);
        ImGui::PushStyleColor(ImGuiCol_Text,t.Text);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled,t.Muted);
        ImGui::PushStyleColor(ImGuiCol_TextSelectedBg,ImVec4(t.Accent.x,t.Accent.y,t.Accent.z,.5f));
        ImGuiInputTextFlags flags = o.Flags;
        if (o.ReadOnly) flags |= ImGuiInputTextFlags_ReadOnly;
        if (o.Mode==TextMode::Password) flags |= ImGuiInputTextFlags_Password;
        if (o.Mode==TextMode::Numeric) flags |= ImGuiInputTextFlags_CharsDecimal;
        if (multiline)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,Px(ImVec2(10,8),t));
            changed = ImGui::InputTextMultiline("##input",buffer,capacity,ImVec2(fieldW,height),flags);
            ImGui::PopStyleVar();
            if (!*buffer && !ImGui::IsItemActive() && o.Placeholder && *o.Placeholder)
                Label(d,ImRect(p+ImVec2(left+Px(10,t),Px(8,t)),ImVec2(p.x+width-right-Px(8,t),p.y+height)),
                      o.Placeholder,t.Muted,ImVec2(0,0));
        }
        else
            changed = ImGui::InputTextWithHint("##input",o.Placeholder?o.Placeholder:"",buffer,capacity,flags);
        const bool focus = ImGui::IsItemActive() || ImGui::IsItemFocused();
        const bool hover = ImGui::IsItemHovered();
        ImGui::PopStyleColor(6);
        ImGui::PopStyleVar(3);
        if (showIcon)
        {
            float x = o.IconOnRight ? outer.Max.x-right+(slot-iconSize)/2 : p.x+(slot-iconSize)/2;
            DrawIcon(d,o.Image,ImVec2(x,p.y+(height-iconSize)/2),iconSize);
        }
        if (clear)
        {
            ImRect hit(ImVec2(outer.Max.x-slot,p.y),outer.Max);
            ImGui::SetCursorScreenPos(hit.Min);
            const bool pressed = ImGui::InvisibleButton("##clear",hit.GetSize(),ImGuiButtonFlags_EnableNav);
            if (pressed && *buffer)
            {
                // A clear click transfers focus away from InputText before changing the caller's buffer.
                buffer[0] = '\0';
                changed = true;
                ImGui::MarkItemEdited(ImGui::GetItemID());
            }
            const ImVec2 mid=hit.GetCenter();
            const float r=Px(4,t);
            const ImU32 col=Color(ImGui::IsItemHovered()?t.Text:t.Muted);
            d->AddLine(mid-ImVec2(r,r),mid+ImVec2(r,r),col,Px(1.5f,t));
            d->AddLine(mid+ImVec2(-r,r),mid+ImVec2(r,-r),col,Px(1.5f,t));
            ImGui::SetItemTooltip("Clear");
        }
        const ImGuiID animId=w->GetID("##border");
        const float f=Animate(animId,"focus",focus?1.0f:0.0f,t,t.Animations.TextFocus);
        if (Mono(t))
            d->AddLine({outer.Min.x,outer.Max.y-1},{outer.Max.x,outer.Max.y-1},Color(Mix(hover?t.Muted:t.Border,t.Accent,f)),Px(1,t));
        else if (Slate(t) && (f>.001f || hover))
            d->AddLine({outer.Min.x+Px(6,t),outer.Max.y-1},{outer.Max.x-Px(6,t),outer.Max.y-1},Color(Mix(t.Border,t.Accent,f)),Px(1,t));
        else if (Nebula(t) && (f>.001f || hover))
        {
            auto edge=t.Accent; edge.w*=.18f+.53f*f;
            d->AddRect(outer.Min,outer.Max,Color(edge),multiline?Px(t.Rounding,t):Pill(outer),0,Px(1,t));
        }
        else if (t.BorderSize>0 && (!Orbit(t) || f>.001f || hover))
            d->AddRect(outer.Min,outer.Max,Color(Mix(hover?t.Muted:t.Border,t.Accent,f)),Px(t.Rounding,t),0,Px(t.BorderSize,t));
        // Reserve the entire rect, even when the native input occupies only part of it.
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(width,height));
        ImGui::EndGroup();
        ImGui::PopID();
        ImGui::EndDisabled();
        return changed;
    }
}
