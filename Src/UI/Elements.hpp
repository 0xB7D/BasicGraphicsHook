#pragma once
#include <imgui.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

// Use from the UI thread. No controls are added to the sample window.
namespace GraphicsHooks
{
    enum class Toast { Success, Warning, Error, Info };

    namespace Elements
    {
        inline constexpr const char* SeverityLabels[] = {"Success", "Warning", "Error", "Info"};
        inline constexpr ImU32 SeverityColors[] = {
                IM_COL32(92,225,164,255), IM_COL32(255,195,91,255),
                IM_COL32(255,112,122,255), IM_COL32(117,182,255,255)};

        struct Notice
        {
            Toast type{};
            std::string text;
            float duration = 0;
            float age = 0;
            ImFont* font = nullptr;
            float size = 0, wrap = 0, height = 0;
        };
        struct State
        {
            std::array<Notice, 4> notices{};
            int count = 0;
            ImGuiID capture = 0;
            int lastFrame = -1;
        };
        inline State state;
        inline float MinValue(float a, float b) { return a < b ? a : b; }

        inline void DrawNotices(bool animate)
        {
            auto& s = state;
            if (!s.count) return;
            const auto* vp = ImGui::GetMainViewport();
            const float em = ImGui::GetFontSize();
            const float width = MinValue(vp->WorkSize.x - 2*em, 21*em);
            float bottom = vp->WorkPos.y + vp->WorkSize.y - em;
            int kept = 0;
            for (int i = 0; i < s.count; ++i)
            {
                auto& n = s.notices[i];
                if (n.age >= n.duration) continue;
                if (kept != i) s.notices[kept] = std::move(n);
                ++kept;
            }
            for (int i = kept; i < s.count; ++i)
            {
                // A moved string may still own the old destination's heap block.
                std::string{}.swap(s.notices[i].text);
                s.notices[i] = Notice{};
            }
            s.count = kept;
            for (int i = s.count - 1; i >= 0; --i)
            {
                auto& n = s.notices[i];
                const float left = n.duration - n.age;
                float alpha = animate ? MinValue(1.f, MinValue((n.age + 0.016f)/0.18f, left/0.24f)) : 1.f;
                alpha = alpha * alpha * (3.f - 2.f * alpha);
                n.age += ImGui::GetIO().DeltaTime;
                if (width < 6*em) continue;
                const float wrap = width - 2*em;
                if (n.font != ImGui::GetFont() || n.size != em || n.wrap != wrap)
                {
                    n.font = ImGui::GetFont();
                    n.size = em;
                    n.wrap = wrap;
                    n.height = ImGui::CalcTextSize(n.text.c_str(), nullptr, false, wrap).y;
                }
                const float height = 2.85f*em + MinValue(n.height, 5*em);
                const float top = bottom - height;
                if (top < vp->WorkPos.y) continue;
                const float x = vp->WorkPos.x + vp->WorkSize.x - width - em + (1-alpha)*3*em;
                auto fade = [alpha](ImU32 color)
                {
                    return (color & ~IM_COL32_A_MASK) | (ImU32(alpha*255.f) << IM_COL32_A_SHIFT);
                };
                auto* draw = ImGui::GetForegroundDrawList();
                const int style = static_cast<int>(n.type);
                const auto accent = fade(SeverityColors[style]);
                draw->AddRectFilled({x,top}, {x+width,bottom}, fade(IM_COL32(26,28,35,255)), em*.55f);
                draw->AddRect({x,top}, {x+width,bottom}, fade(IM_COL32(58,62,74,255)), em*.55f);
                draw->AddCircleFilled({x+em,top+1.15f*em}, .22f*em, accent);
                draw->AddText({x+1.55f*em,top+.65f*em}, accent, SeverityLabels[style]);
                draw->PushClipRect({x,top}, {x+width,bottom-.55f*em}, true);
                draw->AddText(nullptr, 0, {x+em,top+2*em}, fade(IM_COL32_WHITE), n.text.c_str(), nullptr, wrap);
                draw->PopClipRect();
                draw->AddRectFilled({x+em,bottom-.4f*em}, {x+em+wrap*left/n.duration,bottom-.28f*em}, accent);
                bottom = top - em*.5f;
            }
        }
    }

    inline void Notify(Toast type, const char* message, float seconds = 3.f)
    {
        if (!message || !*message || !std::isfinite(seconds) || seconds <= 0 ||
            type < Toast::Success || type > Toast::Info) return;
        auto& s = Elements::state;
        Elements::Notice next{type, message, seconds};
        if (s.count == 4)
        {
            for (int i = 1; i < 4; ++i) s.notices[i-1] = std::move(s.notices[i]);
            --s.count;
        }
        s.notices[s.count++] = std::move(next);
    }

    inline bool IsBindingKey() noexcept { return Elements::state.capture != 0; }

    inline bool Keybind(const char* label, ImGuiKey& key)
    {
        auto& s = Elements::state;
        ImGui::PushID(label);
        const auto id = ImGui::GetID("##key");
        const bool armed = s.capture == id;
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine();
        const char* name = key == ImGuiKey_None ? "Unbound" : ImGui::GetKeyName(key);
        char caption[96];
        std::snprintf(caption, sizeof(caption), "%s###bind", armed ? "Press a key" : name);
        const bool clicked = ImGui::Button(caption);
        if (clicked) s.capture = armed ? 0 : id;
        bool changed = false;
        if (armed && !clicked)
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsItemHovered())
                s.capture = 0;
            for (int k = ImGuiKey_Tab; s.capture == id && k < ImGuiKey_GamepadStart; ++k)
            {
                const auto pressed = static_cast<ImGuiKey>(k);
                if (!ImGui::IsKeyPressed(pressed, false)) continue;
                s.capture = 0;
                if (pressed != ImGuiKey_Escape)
                {
                    const auto value = pressed == ImGuiKey_Backspace ? ImGuiKey_None : pressed;
                    changed = key != value;
                    key = value;
                }
            }
        }
        if (s.capture == id)
        {
            s.lastFrame = ImGui::GetFrameCount();
            ImGui::SetNextFrameWantCaptureKeyboard(true);
            ImGui::SetItemTooltip("Esc cancels. Backspace clears.");
        }
        ImGui::PopID();
        return changed;
    }

    inline bool AccentPicker(const char* label = "Accent")
    {
        const auto current = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        float rgb[] = {current.x, current.y, current.z};
        if (!ImGui::ColorEdit3(label, rgb, ImGuiColorEditFlags_DisplayRGB |
            ImGuiColorEditFlags_Uint8 | ImGuiColorEditFlags_NoOptions)) return false;
        SetAccent(rgb[0], rgb[1], rgb[2]);
        return true;
    }
}
