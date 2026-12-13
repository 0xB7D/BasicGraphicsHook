#include "GraphicsHook.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    namespace
    {
        Input::Binding actions[] = {
            {{ImGuiKey_K,ImGuiMod_Ctrl | ImGuiMod_Shift},Input::Mode::Toggle},
            {{ImGuiKey_MouseX1},Input::Mode::Hold},
            {{ImGuiKey_MouseWheelY,0,1},Input::Mode::Press},
            {{ImGuiKey_F8},Input::Mode::Release}
        };
        bool latch=false, held=false;
        int steps=0, releases=0;
        bool captureMouse=false, captureKeys=false;
        const char* tracks[]={"Lead","Drums","Bass","Keys"};
        const char* selected=nullptr;
        float interval=.32f;
    }

    void OnInitialize()
    {
        Input::KeyboardNavigation();
        Input::DoubleClickTiming(interval);
        for (auto& action : actions) action.Reset();
#if USE_NOVA_UI
        auto& bar=MenuWindow().Bar;
        bar.Title="Input Lab";
        bar.ShowMinimize=true;
        bar.ShowIcon=true;
        bar.ApplicationIcon=Icons::Image(Icons::Sliders,Colors::Rgb(106,222,193));
#endif
    }

    void OnShutdown() {}
    void OnRender() {}

    void OnMenu()
    {
        const bool editing=IsBindingKey();
        if (ImGui::BeginTabBar("##input"))
        {
            if (ImGui::BeginTabItem("Shortcuts"))
            {
                const char* names[]={"Toggle","Hold","Press","Release"};
                for (int i=0;i<4;++i)
                {
                    const auto result=Input::Edit(names[i],actions,i);
                    if (result==Input::EditResult::Conflict)
                        Notify(Toast::Warning,"Shortcut already assigned");
                    if (result==Input::EditResult::Changed)
                        Notify(Toast::Success,"Binding updated");
                }
                ImGui::TextWrapped("Click a binding. Esc cancels and Backspace clears.");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Tracks"))
            {
                ImGui::TextWrapped("Drag to reorder. Double-click to select.");
                auto list=ImGui::GetID("##tracks");
                int source=-1, destination=-1;
                for (int i=0;i<4;++i)
                {
                    bool activate=ImGui::Selectable(tracks[i],selected==tracks[i],ImGuiSelectableFlags_AllowDoubleClick);
                    if (activate && (Input::DoubleClicked() || ImGui::IsKeyPressed(ImGuiKey_Enter,false)))
                        selected=tracks[i];
                    int from=Input::ReorderItem(list,i,4,tracks[i]);
                    if (from>=0) { source=from; destination=i; }
                }
                if (source>=0) Input::Move<const char*>(tracks,source,destination);
                ImGui::Text("Selected track   %s",selected ? selected : "None");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Interaction"))
            {
                ImGui::Checkbox("Capture mouse",&captureMouse);
                ImGui::Checkbox("Capture keyboard",&captureKeys);
                ImGui::SetNextItemWidth(-1);
                if (ImGui::SliderFloat("##timing",&interval,.15f,.60f,"Double-click   %.2f s"))
                    Input::DoubleClickTiming(interval);
                ImGui::TextWrapped("Unchecked uses normal ImGui capture. Use Tab, arrows and Enter to navigate.");
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        if (!IsBindingKey())
            Input::CaptureNextFrame(captureMouse ? Input::Capture::Always : Input::Capture::Automatic,
                                    captureKeys ? Input::Capture::Always : Input::Capture::Automatic);
        latch=actions[0].Update();
        held=actions[1].Update();
        if (actions[2].Update()) ++steps;
        if (actions[3].Update()) ++releases;
        ImGui::Separator();
        ImGui::TextWrapped("Toggle %s   Hold %s   Press %d   Release %d",
                           latch?"ON":"off",held?"ON":"off",steps,releases);
        if (!editing && !IsBindingKey() && !ImGui::IsAnyItemActive() &&
            !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape,false))
            SetMenuVisible(false);
    }
}
#endif
