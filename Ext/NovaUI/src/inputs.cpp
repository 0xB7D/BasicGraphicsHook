#include "detail.hpp"
#include <cstdio>

namespace Nova
{
    namespace
    {
        bool DropdownImpl(const char* label, const char* const* items, int count, int* single,
                          bool* multiple, DropdownState* search, const Theme& t)
        {
            if (!label || ImGui::GetCurrentWindow()->SkipItems) return false;
            if (!items || count < 0 || (!single && !multiple)) count = 0;
            auto name = [&](int i) { return items[i] ? items[i] : ""; };
            const char* preview = count ? "Select..." : "No options";
            char summary[64]{};
            if (single && *single >= 0 && *single < count)
                preview = name(*single);
            if (multiple && count)
            {
                int total = 0, last = 0;
                for (int i=0; i<count; ++i)
                    if (multiple[i]) { ++total; last = i; }
                std::snprintf(summary,sizeof(summary),"%d of %d selected",total,count);
                preview = total == 1 ? name(last) : summary;
            }

            const ImGuiID owner = ImGui::GetID(label);
            ImGui::PushID(label);
            ImGui::BeginGroup();
            const auto* end = ImGui::FindRenderedTextEnd(label);
            if (end != label) ImGui::TextUnformatted(label,end);
            const int limit = search ? ImClamp(search->VisibleRows,1,16) : 6;
            const int rows = ImClamp(count,1,limit);
            const float row = ImGui::GetFrameHeightWithSpacing();
            const float height = rows*row;
            const float width = ImMax(1.f,ImGui::GetContentRegionAvail().x);
            ImGui::BeginDisabled(count == 0);
            ImGui::SetNextItemWidth(width);
            ImGui::SetNextWindowSizeConstraints({width,0},{width,FLT_MAX});
            bool changed = false;
            if (ImGui::BeginCombo("##selector",preview))
            {
                // ImGui reuses combo windows at each popup depth. Scope child IDs by owner.
                ImGui::PushID(static_cast<int>(owner));
                const bool opened = ImGui::IsWindowAppearing();
                const auto key = ImGui::GetID("##reveal");
                if (opened) Detail::ResetAnimation(key,"fade",0);
                const float fade = Detail::Animate(key,"fade",1,t,t.Animations.TabContent,t.Animations.ContentCurve);
                ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*(.25f+.75f*fade));

                bool edited = false, accept = false;
                if (search)
                {
                    if (opened)
                    {
                        if (!search->KeepSearch) search->Search[0] = 0;
                        ImGui::SetKeyboardFocusHere();
                    }
                    ImGui::SetNextItemWidth(-1);
                    accept = ImGui::InputTextWithHint("##find","Search...",search->Search,
                        sizeof(search->Search),ImGuiInputTextFlags_EnterReturnsTrue);
                    edited = ImGui::IsItemEdited();
                }
                auto matches = [&](int i)
                {
                    return !search || !search->Search[0] || ImStristr(name(i),nullptr,search->Search,nullptr);
                };
                if (multiple)
                {
                    const bool all = ImGui::SmallButton("Select all");
                    ImGui::SameLine();
                    const bool clear = ImGui::SmallButton("Clear");
                    if (all || clear)
                    {
                        for (int i=0; i<count; ++i)
                            if (matches(i) && multiple[i] != all) { multiple[i] = all; changed = true; }
                    }
                }

                bool close = false;
                const float room = ImGui::GetContentRegionAvail().y;
                const float listHeight = ImGui::IsWindowAppearing() || room < row ? height : ImMin(height,room);
                if (ImGui::BeginChild("##options",{0,listHeight},0,ImGuiWindowFlags_NoBackground))
                {
                    if (opened || edited) ImGui::SetScrollY(0);
                    int shown = 0;
                    auto submit = [&](int i)
                    {
                        ImGui::PushID(i);
                        const bool selected = single ? *single == i : multiple[i];
                        const bool pressed = ImGui::Selectable("##row", selected,
                            ImGuiSelectableFlags_NoAutoClosePopups | static_cast<int>(ImGuiSelectableFlags_NoPadWithHalfSpacing),
                            {0,ImGui::GetFrameHeight()});
                        if (ImGui::IsItemVisible())
                        {
                            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
                            const float pad = Detail::Px(9,t);
                            const float mark = ImGui::GetFontSize()*.85f;
                            auto* draw = ImGui::GetWindowDrawList();
                            const ImVec2 pos(a.x+pad, (a.y+b.y-mark)*.5f);
                            if (multiple)
                                draw->AddRect(pos,pos+ImVec2(mark,mark),Detail::Color(selected?t.Accent:t.Muted),mark*.2f);
                            if (selected)
                                ImGui::RenderCheckMark(draw,pos+ImVec2(1,1),Detail::Color(t.Text),mark-2);
                            Detail::Label(draw,ImRect(ImVec2(a.x+pad*2+mark,a.y),b),name(i),t.Text,{0,.5f});
                        }
                        if (pressed || (accept && shown == 0))
                        {
                            if (single)
                            {
                                changed = *single != i;
                                *single = i;
                                close = true;
                            }
                            else
                            {
                                multiple[i] = !multiple[i];
                                changed = true;
                            }
                        }
                        ImGui::PopID();
                        ++shown;
                    };
                    if ((!search || !search->Search[0]) && count>limit)
                    {
                        // Only the visible range needs selectable items. Keep Enter
                        // mapped to the first result even if the list is scrolled.
                        ImGuiListClipper clipper;
                        clipper.Begin(count);
                        if (accept) clipper.IncludeItemByIndex(0);
                        while (clipper.Step())
                            for (int i=clipper.DisplayStart;i<clipper.DisplayEnd;++i) submit(i);
                    }
                    else
                    {
                        for (int i=0;i<count;++i)
                            if (matches(i)) submit(i);
                    }
                    if (!shown) ImGui::TextDisabled("No matches");
                }
                ImGui::EndChild();
                if (close) ImGui::CloseCurrentPopup();
                ImGui::PopStyleVar();
                ImGui::PopID();
                ImGui::EndCombo();
            }
            ImGui::EndDisabled();
            ImGui::EndGroup();
            ImGui::PopID();
            return changed;
        }
    }

    bool SearchDropdown(const char* label, const char* const* items, int count, int* selected,
                        DropdownState& state, const Theme& theme)
    {
        return DropdownImpl(label,items,count,selected,nullptr,&state,theme);
    }

    bool MultiSelect(const char* label, const char* const* items, int count, bool* selected,
                     DropdownState* search, const Theme& theme)
    {
        return DropdownImpl(label,items,count,nullptr,selected,search,theme);
    }

    float ProgressBar(const char* label, float fraction, const ProgressOptions& o, const Theme& t)
    {
        const float target = std::isfinite(fraction) ? ImSaturate(fraction) : 0.f;
        if (!label || ImGui::GetCurrentWindow()->SkipItems) return target;
        const auto id = ImGui::GetID(label);
        const float duration = o.Animate ? o.Duration : 0.f;
        const float value = Detail::Animate(id,"progress",target,t,duration,Easing::EaseOutCubic);
        const float width = ImMax(1.f,ImGui::GetContentRegionAvail().x);
        const float height = Detail::Px(ImMax(1.f,o.Height),t);
        const auto* end = ImGui::FindRenderedTextEnd(label);
        ImGui::BeginGroup();
        if (end != label || o.ShowPercent)
        {
            auto pos = ImGui::GetCursorScreenPos();
            auto* draw = ImGui::GetWindowDrawList();
            float available = width;
            if (o.ShowPercent)
            {
                char percent[12]{};
                std::snprintf(percent,sizeof(percent),"%.0f%%",value*100.f);
                const float offset = ImMax(0.f,width-ImGui::CalcTextSize(percent).x);
                draw->AddText({pos.x+offset,pos.y},Detail::Color(t.Text),percent);
                available = offset - ImGui::GetStyle().ItemInnerSpacing.x;
            }
            Detail::Label(draw,ImRect(pos,pos+ImVec2(available,ImGui::GetTextLineHeight())),label,t.Text,{0,0});
            ImGui::Dummy({width,ImGui::GetTextLineHeight()});
        }
        const auto start = ImGui::GetCursorScreenPos();
        ImGui::Dummy({width,height});
        if (ImGui::IsItemVisible())
        {
            auto* draw = ImGui::GetWindowDrawList();
            const auto finish = start+ImVec2(width,height);
            draw->AddRectFilled(start,finish,Detail::Color(t.Surface),Detail::Ember(t)?Detail::Px(2,t):height*.5f);
            if (value > 0)
                draw->AddRectFilled(start,start+ImVec2(width*value,height),Detail::Color(t.Accent),Detail::Ember(t)?Detail::Px(2,t):height*.5f);
        }
        ImGui::EndGroup();
        return value;
    }
}
