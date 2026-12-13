#pragma once
#include "GraphicsHook.hpp"
#include <imgui.h>

namespace GraphicsHooks::UI
{
    inline float effectiveScale = 1.0f;
    inline void ApplyStyle(float dpi, bool force = false)
    {
        static int previousAccent = -1;
        static float previousSize = 0;
        static Theme previousTheme = Theme::Dark;
        const auto& prefs = Detail::prefs;
        if (!(dpi >= 0.5f && dpi <= 5.0f)) dpi = 1.0f;
        const float scale = prefs.scale * (prefs.dpi ? dpi : 1.0f);
#if USE_NOVA_UI
        static unsigned appliedRevision = 0;
        const bool custom = Nova::CustomStyle::active;
        if (appliedRevision != Nova::CustomStyle::revision) force = true;
        appliedRevision = Nova::CustomStyle::revision;
        novaTheme.Animations.Enabled = prefs.animate && (!custom || Nova::CustomStyle::value.Animations.Enabled);
#endif
        if (!force && previousSize == prefs.fontSize && previousTheme == prefs.theme &&
            effectiveScale == scale && previousAccent == prefs.accent) return;
        previousAccent = prefs.accent;
        effectiveScale = scale;
        previousSize = prefs.fontSize;
        previousTheme = prefs.theme;
        auto& style = ImGui::GetStyle();
        style = ImGuiStyle{};
        if (prefs.theme == Theme::Light) ImGui::StyleColorsLight();
        else if (prefs.theme == Theme::Classic) ImGui::StyleColorsClassic();
        else ImGui::StyleColorsDark();
#if USE_NOVA_UI
        novaTheme = custom ? Nova::CustomStyle::value : Nova::Theme{};
        novaTheme.Scale = scale;
        novaTheme.Animations.Enabled = prefs.animate && novaTheme.Animations.Enabled;
        if (!custom && prefs.theme != Theme::Dark)
        {
            auto* c = style.Colors;
            novaTheme.Window = c[ImGuiCol_WindowBg];
            novaTheme.Text = c[ImGuiCol_Text];
            novaTheme.Muted = c[ImGuiCol_TextDisabled];
            novaTheme.Surface = c[ImGuiCol_FrameBg];
            novaTheme.TitleBar = c[ImGuiCol_TitleBg];
            novaTheme.Hover = c[ImGuiCol_FrameBgHovered];
            novaTheme.Pressed = c[ImGuiCol_FrameBgActive];
            novaTheme.Border = c[ImGuiCol_Border];
            novaTheme.TabSelected = c[ImGuiCol_Header];
            novaTheme.Accent = c[ImGuiCol_CheckMark];
            novaTheme.Handle = c[ImGuiCol_SliderGrabActive];
        }
        Nova::ApplyTheme(novaTheme);
#else
        style.WindowRounding = 8;
        style.FrameRounding = 4;
        style.WindowPadding = ImVec2(14, 14);
        style.FramePadding = ImVec2(7, 5);
        style.ScaleAllSizes(scale);
#endif
        if (prefs.accent >= 0)
        {
            const int rgb = prefs.accent;
            const ImVec4 color(((rgb >> 16) & 255) / 255.f, ((rgb >> 8) & 255) / 255.f,
                (rgb & 255) / 255.f, 1.f);
#if USE_NOVA_UI
            novaTheme.Accent = color;
            const float light = .2126f*color.x + .7152f*color.y + .0722f*color.z;
            novaTheme.Handle = light > .62f ? ImVec4(.1f,.1f,.12f,1) : ImVec4(.96f,.97f,1,1);
#endif
            for (auto index : {ImGuiCol_CheckMark, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive,
                ImGuiCol_NavCursor, ImGuiCol_SeparatorActive, ImGuiCol_ResizeGripActive})
                style.Colors[index] = color;
            style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(color.x, color.y, color.z, .4f);
        }
        style.FontSizeBase = prefs.fontSize;
        style.FontScaleDpi = scale;
    }

    // Per-window state keeps independent menus and recreated contexts separate.
    inline float AdvanceReveal(float progress, bool open, float duration)
    {
        if (!UIAnimationsEnabled()) return open ? 1.0f : 0.0f;
        const float delta = ImGui::GetIO().DeltaTime / duration;
        progress += open ? delta : -delta;
        return progress < 0 ? 0 : (progress > 1 ? 1 : progress);
    }

    inline float EaseReveal(float t)
    {
        return t * t * (3.0f - 2.0f * t);
    }

    inline bool Choice(const char* label, int& selection, const char* const* names, int count)
    {
        ImGui::PushID(label);
        auto* storage = ImGui::GetStateStorage();
        const auto key = ImGui::GetID("##popupTime");
        const auto seen = ImGui::GetID("##popupFrame");
        const int frame = ImGui::GetFrameCount();
        const float previous = storage->GetInt(seen, -1) == frame - 1 ? storage->GetFloat(key) : 0;
        const float progress = AdvanceReveal(previous, true, 0.14f);
        const float amount = EaseReveal(progress);
        if (progress < 1)
        {
            const float row = ImGui::GetTextLineHeightWithSpacing();
            const float height = 2 * ImGui::GetStyle().WindowPadding.y + row * (1 + (count - 1) * amount);
            ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(FLT_MAX, height));
        }
        bool changed = false;
        const char* preview = selection >= 0 && selection < count ? names[selection] : "Custom";
        if (ImGui::BeginCombo(label, preview))
        {
            storage->SetFloat(key, progress);
            storage->SetInt(seen, frame);
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * (0.25f + 0.75f * amount));
            for (int i = 0; i < count; ++i)
            {
                const bool current = i == selection;
                if (ImGui::Selectable(names[i], current))
                {
                    selection = i;
                    changed = true;
                }
                if (current) ImGui::SetItemDefaultFocus();
            }
            ImGui::PopStyleVar();
            ImGui::EndCombo();
        }
        ImGui::PopID();
        return changed;
    }

    inline void AppearanceControls();

    inline void AppearancePanel()
    {
        const bool open = ImGui::CollapsingHeader("Appearance");
        auto* storage = ImGui::GetStateStorage();
        const auto key = ImGui::GetID("##appearanceTime");
        const auto heightKey = ImGui::GetID("##appearanceHeight");
        const float progress = AdvanceReveal(storage->GetFloat(key), open, 0.18f);
        storage->SetFloat(key, progress);
        if (progress <= 0) return;
        const float amount = EaseReveal(progress);
        const float full = storage->GetFloat(heightKey, ImGui::GetFrameHeightWithSpacing() * 9);
        const float height = full * amount;
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * amount);
        const bool draw = ImGui::BeginChild("##appearanceBody", ImVec2(0, height > 1 ? height : 1),
            ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse);
        if (draw)
        {
            const float start = ImGui::GetCursorPosY();
            ImGui::BeginDisabled(!open);
            AppearanceControls();
            ImGui::EndDisabled();
            storage->SetFloat(heightKey, ImGui::GetCursorPosY() - start + 1);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
    }

    inline void AppearanceControls()
    {
        auto& prefs = Detail::prefs;
        int theme = static_cast<int>(prefs.theme);
        const char* themes[] = {"Dark", "Light", "Classic"};
        if (Choice("Theme", theme, themes, 3)) SetTheme(static_cast<Theme>(theme));
#if USE_NOVA_UI
        Nova::SliderOptions options;
        options.Format = "%.2fx";
        options.Step = 0.05f;
        Nova::SliderFloat("UI scale", &prefs.scale, 0.75f, 2.0f, options, novaTheme);
        options.Format = "%.0f px";
        options.Step = 1.0f;
        Nova::SliderFloat("Font size", &prefs.fontSize, 12, 32, options, novaTheme);
        Nova::ToggleOptions toggle;
        toggle.AlignRight = true;
        Nova::Toggle("Follow display DPI", &prefs.dpi, toggle, novaTheme);
        Nova::Toggle("Animations", &prefs.animate, toggle, novaTheme);
#else
        ImGui::SliderFloat("UI scale", &prefs.scale, 0.75f, 2.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderFloat("Font size", &prefs.fontSize, 12, 32, "%.0f px", ImGuiSliderFlags_AlwaysClamp);
        ImGui::Checkbox("Follow display DPI", &prefs.dpi);
        ImGui::Checkbox("Animations", &prefs.animate);
#endif
        const int keys[] = {0x2D, 0x24, 0x23, 0x75, 0x77, 0x79, 0x7B};
        const char* names[] = {"Insert", "Home", "End", "F6", "F8", "F10", "F12"};
        int selected = -1;
        for (int i = 0; i < 7; ++i) if (prefs.key == keys[i]) selected = i;
        if (Choice("Menu key", selected, names, 7)) SetMenuKey(keys[selected]);
#if USE_NOVA_UI
        if (Nova::Button("Reset appearance", {}, novaTheme)) ResetAppearance();
#else
        if (ImGui::Button("Reset appearance")) ResetAppearance();
#endif
    }
}
