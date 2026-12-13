#include "Profiles.hpp"

#if ENABLE_IMGUI
namespace GraphicsHooks::App
{
    namespace
    {
        struct Settings
        {
            bool enabled=true;
            float intensity=.65f;
            int samples=64;
            std::string caption="Monitor";
            ImVec4 tint{.32f,.85f,.74f,1.f};
            Input::Binding action{{ImGuiKey_M,ImGuiMod_Ctrl},Input::Mode::Press};

            void Fields(Profiles::Archive& ar)
            {
                ar.Field("enabled",enabled);
                ar.Field("intensity",intensity,0.f,1.f);
                ar.Field("samples",samples,8,128);
                ar.Field("caption",caption,47);
                ar.Field("tint",tint);
                ar.Field("shortcut",action);
            }
        };
        Settings settings;
        char profile[49]="Default";
        char caption[48]="Monitor";
        std::vector<std::string> names;
        bool refresh=true;

        void Report(Profiles::Result status,const char* success)
        {
            if (status==Profiles::Result::Ok) Notify(Toast::Success,success);
            else Notify(Toast::Warning,Profiles::Message(status));
        }
        void Sync(Profiles::Result status,const char* success)
        {
            if (status==Profiles::Result::Ok)
                std::snprintf(caption,sizeof caption,"%s",settings.caption.c_str());
            Report(status,success);
        }
    }

    void OnInitialize()
    {
        refresh=true;
        settings.action.Reset();
        Input::KeyboardNavigation();
#if USE_NOVA_UI
        auto& bar=MenuWindow().Bar;
        bar.Title="Profile Studio";
        bar.ShowMinimize=bar.ShowIcon=true;
        bar.ApplicationIcon=Icons::Image(Icons::Sliders,Colors::Rgb(105,225,199));
#endif
    }
    void OnShutdown() {}
    void OnRender() {}

    void OnMenu()
    {
        static const Profiles::Store store("ProfileStudio");
        if (refresh)
        {
            const auto result=store.List(names);
            if (result!=Profiles::Result::Ok) Report(result,"");
            refresh=false;
        }
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x*.57f);
        ImGui::InputTextWithHint("##name","Profile name",profile,sizeof profile);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1);
        if (ImGui::BeginCombo("##profiles","Saved profiles"))
        {
            for (const auto& name:names)
                if (ImGui::Selectable(name.c_str(),name==profile))
                    std::snprintf(profile,sizeof profile,"%s",name.c_str());
            if (names.empty()) ImGui::TextDisabled("No saved profiles");
            if (ImGui::Selectable("Refresh list##refresh")) refresh=true;
            ImGui::EndCombo();
        }
        if (ImGui::Button("Save"))
        {
            auto result=store.Save(profile,settings);
            refresh=result==Profiles::Result::Ok;
            Report(result,"Profile saved");
        }
        ImGui::SameLine();
        if (ImGui::Button("Load")) Sync(store.Load(profile,settings),"Profile loaded");
        ImGui::SameLine();
        if (ImGui::Button("Reset")) ImGui::OpenPopup("Reset profile?");
        if (ImGui::BeginPopupModal("Reset profile?",nullptr,ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Write defaults to '%s'?",profile);
            if (ImGui::Button("Reset saved profile"))
            {
                auto result=store.Reset(profile,settings);
                refresh=result==Profiles::Result::Ok;
                Sync(result,"Defaults saved");
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        if (ImGui::BeginTabBar("##fields"))
        {
            if (ImGui::BeginTabItem("Display"))
            {
                ImGui::Checkbox("Enabled",&settings.enabled);
                ImGui::SliderFloat("Intensity",&settings.intensity,0,1,"%.2f",ImGuiSliderFlags_AlwaysClamp);
                ImGui::SliderInt("Samples",&settings.samples,8,128,"%d",ImGuiSliderFlags_AlwaysClamp);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Style and input"))
            {
                if (ImGui::InputText("Caption",caption,sizeof caption)) settings.caption=caption;
                ImGui::ColorEdit4("Tint",&settings.tint.x,ImGuiColorEditFlags_NoInputs);
                Input::Edit("Toggle display",std::span<Input::Binding>(&settings.action,1),0);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        if (settings.action.Update()) settings.enabled=!settings.enabled;
        if (settings.enabled)
        {
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram,settings.tint);
            const int active=static_cast<int>(std::round(settings.intensity*settings.samples));
            char preview[96];
            std::snprintf(preview,sizeof preview,"%s   %d / %d",settings.caption.c_str(),active,settings.samples);
            ImGui::ProgressBar(float(active)/settings.samples,{-1,0},preview);
            ImGui::PopStyleColor();
        }
    }
}
#endif
