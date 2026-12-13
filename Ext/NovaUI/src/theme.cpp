#include "detail.hpp"

namespace Nova
{
    const Theme& DefaultTheme()
    {
        static const Theme theme;
        return theme;
    }

    void ApplyTheme(const Theme& t)
    {
        ImGuiStyle& s = ImGui::GetStyle();
        s = ImGuiStyle();
        ImGui::StyleColorsDark();
        s.WindowRounding = s.ChildRounding = s.FrameRounding = s.PopupRounding = s.TabRounding = t.Rounding;
        s.WindowBorderSize = s.ChildBorderSize = s.FrameBorderSize = s.PopupBorderSize = t.BorderSize;
        s.WindowPadding = t.WindowPadding;
        s.FramePadding = t.FramePadding;
        s.ItemSpacing = t.ItemSpacing;
        s.ItemInnerSpacing = t.InnerSpacing;
        s.ScrollbarSize = ImMax(4.f,t.ScrollbarWidth);
        s.ScrollbarRounding = 8;
        s.GrabRounding = 8;
        s.GrabMinSize = 14;
        s.DisabledAlpha = 0.48f;
        s.Colors[ImGuiCol_Text] = t.Text;
        s.Colors[ImGuiCol_TextDisabled] = t.Muted;
        s.Colors[ImGuiCol_WindowBg] = t.Window;
        s.Colors[ImGuiCol_ChildBg] = t.Window;
        s.Colors[ImGuiCol_PopupBg] = t.TitleBar;
        s.Colors[ImGuiCol_Border] = t.Border;
        s.Colors[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
        s.Colors[ImGuiCol_FrameBg] = t.Surface;
        s.Colors[ImGuiCol_FrameBgHovered] = t.Hover;
        s.Colors[ImGuiCol_FrameBgActive] = t.Pressed;
        s.Colors[ImGuiCol_Button] = t.Surface;
        s.Colors[ImGuiCol_ButtonHovered] = t.Hover;
        s.Colors[ImGuiCol_ButtonActive] = t.Pressed;
        s.Colors[ImGuiCol_Header] = t.TabSelected;
        s.Colors[ImGuiCol_HeaderHovered] = t.Hover;
        s.Colors[ImGuiCol_HeaderActive] = t.Pressed;
        s.Colors[ImGuiCol_CheckMark] = t.Accent;
        s.Colors[ImGuiCol_SliderGrab] = t.Handle;
        s.Colors[ImGuiCol_SliderGrabActive] = t.Handle;
        s.Colors[ImGuiCol_Separator] = t.Border;
        s.Colors[ImGuiCol_NavCursor] = t.Accent;
        s.Colors[ImGuiCol_TextSelectedBg] = ImVec4(t.Accent.x, t.Accent.y, t.Accent.z, 0.5f);
        s.Colors[ImGuiCol_TitleBg] = s.Colors[ImGuiCol_TitleBgActive] = t.TitleBar;
        s.Colors[ImGuiCol_Tab] = t.Surface;
        s.Colors[ImGuiCol_TabHovered] = t.Hover;
        s.Colors[ImGuiCol_TabSelected] = t.TabSelected;
        s.ScaleAllSizes(ImMax(0.1f, t.Scale));
        s.FontScaleDpi = ImMax(0.1f, t.Scale);
    }
}
