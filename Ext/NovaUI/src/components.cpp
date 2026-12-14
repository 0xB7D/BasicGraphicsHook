#include "detail.hpp"

namespace Nova
{
    bool AnimatedTabs(const char* id, const TabItem* items, int count, int* selected,
                      const Theme& theme)
    {
        TabOptions options;
        options.SlideSelection = true;
        return Tabs(id, items, count, selected, options, theme);
    }

    bool Sidebar(const char* id, const TabItem* items, int count, int* selected,
                 float width, const Theme& theme)
    {
        TabOptions options;
        options.Orientation = TabOrientation::Vertical;
        options.Width = width;
        options.SlideSelection = true;
        return Tabs(id, items, count, selected, options, theme);
    }

    void Tooltip(const char* text, const Theme& theme, float delay)
    {
        if (!text || !*text || !ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            return;

        // Non-interactive labels have no item ID. Distinguish them by position.
        ImGuiID id = ImGui::GetItemID();
        if (!id)
        {
            const ImVec2 pos = ImGui::GetItemRectMin() - ImGui::GetWindowPos();
            id = ImHashData(&pos, sizeof(pos), ImGui::GetID("##hint"));
        }
        auto* storage = ImGui::GetStateStorage();
        const auto last = ImHashStr("hint-frame", 0, id);
        const auto timer = ImHashStr("hint-time", 0, id);
        const int frame = ImGui::GetFrameCount();
        const int previous = storage->GetInt(last, -2);
        float elapsed = previous >= frame-1 ? storage->GetFloat(timer) : 0;
        if (previous != frame) elapsed += ImGui::GetIO().DeltaTime;
        storage->SetInt(last, frame);
        storage->SetFloat(timer, elapsed);
        delay = ImMax(0.f, delay);
        if (elapsed < delay) return;

        const float duration = theme.AnimationSeconds >= 0 ? theme.AnimationSeconds : theme.Animations.ButtonHover;
        const float alpha = AnimationsEnabled(theme) && duration > 0
            ? Ease(ImSaturate((elapsed-delay)/duration), Easing::EaseOutCubic) : 1.f;
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * alpha);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, theme.TitleBar);
        ImGui::PushStyleColor(ImGuiCol_Text, theme.Text);
        if (ImGui::BeginTooltip())
        {
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImMin(Detail::Px(290,theme), ImGui::GetIO().DisplaySize.x*.8f));
            ImGui::TextUnformatted(text);
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar();
    }

    bool BeginCard(const char* title, const Theme& theme)
    {
        const float pad = Detail::Px(Detail::Mono(theme)?6.f:Detail::Slate(theme)?16.f:Detail::Ember(theme)?12.f:Detail::Orbit(theme)?20.f:12.f,theme);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad,pad));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Detail::Px(theme.Rounding,theme));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, Detail::Px(theme.BorderSize,theme));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Detail::Mono(theme)?ImVec4(0,0,0,0):Detail::Slate(theme)?theme.TitleBar:Detail::Mix(theme.Window,theme.Surface,Detail::Ember(theme)?.92f:Detail::Orbit(theme)?.8f:.5f));
        ImGui::PushStyleColor(ImGuiCol_Border, theme.Border);
        const bool visible = ImGui::BeginChild(title, ImVec2(0,0),
            ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(3);
        if (visible && ImGui::FindRenderedTextEnd(title) != title)
        {
            if (Detail::Ember(theme))
            {
                const auto p=ImGui::GetCursorScreenPos();
                const float height=ImGui::GetTextLineHeight()+Detail::Px(12,theme);
                const ImRect r(p,{p.x+ImGui::GetContentRegionAvail().x,p.y+height});
                auto* d=ImGui::GetWindowDrawList();
                d->AddRectFilled(r.Min,r.Max,Detail::Color(Detail::Mix(theme.Window,theme.Hover,.4f)),Detail::Px(theme.Rounding,theme));
                d->AddRectFilled({r.Min.x,r.Min.y+Detail::Px(4,theme)},{r.Min.x+Detail::Px(3,theme),r.Max.y-Detail::Px(4,theme)},Detail::Color(theme.Accent),Detail::Px(1,theme));
                Detail::Label(d,{{r.Min.x+Detail::Px(11,theme),r.Min.y},r.Max},title,theme.Text,{0,.5f});
                ImGui::Dummy(r.GetSize());
                return visible;
            }
            if (Detail::Nebula(theme) || Detail::Vanguard(theme) || Detail::Mono(theme)) ImGui::PushFont(nullptr,ImGui::GetStyle().FontSizeBase*(Detail::Mono(theme)?1.35f:1.18f));
            ImGui::TextUnformatted(title, ImGui::FindRenderedTextEnd(title));
            if (Detail::Nebula(theme) || Detail::Vanguard(theme) || Detail::Mono(theme)) ImGui::PopFont();
            if (Detail::Slate(theme))
            {
                ImGui::Separator();
            }
            else if (Detail::Mono(theme))
            {
                ImGui::Separator();
            }
            else if (Detail::Vanguard(theme))
            {
                const auto p=ImGui::GetCursorScreenPos();
                auto* d=ImGui::GetWindowDrawList();
                const float w=ImGui::GetContentRegionAvail().x;
                d->AddLine(p,{p.x+w,p.y},Detail::Color(theme.Border));
                d->AddLine(p,{p.x+ImMin(w,Detail::Px(36,theme)),p.y},Detail::Color(theme.Accent),Detail::Px(2,theme));
                ImGui::Dummy({0,Detail::Px(3,theme)});
            }
            else if (Detail::Orbit(theme)) ImGui::Spacing(); else ImGui::Separator();
        }
        return visible;
    }

    void EndCard()
    {
        ImGui::EndChild();
    }
}

namespace Nova
{
    Decision ConfirmDialog(const char* title, const char* message, Confirmation& state,
                           const Theme& theme, const char* confirm, const char* cancel)
    {
        if (state.Requested)
        {
            state = {};
            ImGui::OpenPopup(title);
        }
        if (!ImGui::IsPopupOpen(title)) return Decision::Pending;
        const bool closing = state.Closing != Decision::Pending;
        const float duration = theme.AnimationSeconds >= 0 ? theme.AnimationSeconds :
            (closing ? theme.Animations.PanelClose : theme.Animations.PanelRestore);
        const float step = AnimationsEnabled(theme) && duration > 0 ? ImGui::GetIO().DeltaTime / duration : 1;
        state.Opacity = ImSaturate(state.Opacity + (closing ? -step : step));
        const float alpha = Ease(state.Opacity,theme.Animations.PanelCurve);
        const auto* vp = ImGui::GetMainViewport();
        const auto center = ImGui::GetCurrentWindow()->RootWindow->Rect().GetCenter();
        ImGui::SetNextWindowPos(center+ImVec2(0,Detail::Px(12,theme)*(1-alpha)),
            ImGuiCond_Always,{.5f,.5f});
        ImGui::SetNextWindowSizeConstraints({0,0},vp->WorkSize);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*ImMax(.01f,alpha));
        ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg,ImVec4(0,0,0,.4f));
        Decision result = Decision::Pending;
        if (ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove))
        {
            ImGui::BeginDisabled(closing);
            ImGui::TextUnformatted(title,ImGui::FindRenderedTextEnd(title));
            ImGui::Separator();
            const float width = ImMin(Detail::Px(340,theme),vp->WorkSize.x*.8f);
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+width);
            ImGui::TextUnformatted(message);
            ImGui::PopTextWrapPos();
            ImGui::Dummy({width,0});
            if (ImGui::Button(cancel) || (!closing && ImGui::IsKeyPressed(ImGuiKey_Escape,false)))
                state.Closing = Decision::Cancelled;
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button,theme.Accent);
            if (ImGui::Button(confirm)) state.Closing = Decision::Confirmed;
            ImGui::PopStyleColor();
            ImGui::EndDisabled();
            if (state.Closing != Decision::Pending && (state.Opacity <= 0 || !AnimationsEnabled(theme) || duration <= 0))
            {
                result = state.Closing;
                state = {};
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        return result;
    }
}
