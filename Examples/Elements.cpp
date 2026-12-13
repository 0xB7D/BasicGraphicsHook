#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    static ImGuiKey shortcut = ImGuiKey_F6;

    void OnInitialize() {}
    void OnShutdown() {}

    void OnRender()
    {
        if (IsMenuVisible() && !IsBindingKey() && !ImGui::GetIO().WantTextInput &&
            shortcut != ImGuiKey_None && ImGui::IsKeyPressed(shortcut, false))
            Notify(Toast::Info, "Shortcut pressed");
    }

    void OnMenu()
    {
        if (Keybind("Preview shortcut", shortcut))
            Notify(Toast::Success, shortcut == ImGuiKey_None ? "Shortcut cleared" : "Shortcut updated");
        AccentPicker();
        if (ImGui::Button("Reset accent")) ResetAccent();
        ImGui::Separator();
        if (ImGui::Button("Success")) Notify(Toast::Success, "Changes saved");
        ImGui::SameLine();
        if (ImGui::Button("Info")) Notify(Toast::Info, "Close the menu and this stays visible.");
        if (ImGui::Button("Warning")) Notify(Toast::Warning, "Unsaved changes");
        ImGui::SameLine();
        if (ImGui::Button("Error")) Notify(Toast::Error, "Could not open the file");
    }
}
#endif
