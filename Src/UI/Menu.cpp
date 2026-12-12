#include "GraphicsHook.hpp"
#include "UI/Menu.hpp"
#if ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Style.hpp"
#include <imgui.h>

namespace GraphicsHooks
{
    namespace
    {
        float opacity = 0.0f;
        bool visible = true;
        bool active = false;
        bool failed = false;

        void Invoke(void (*callback)(), const char* error) noexcept
        {
            try
            {
                callback();
            }
            catch (...)
            {
                failed = true;
                Log::Write(error);
            }
        }
    }

    bool UseEmbeddedFont(const unsigned char* bytes, int length)
    {
        if (!ImGui::GetCurrentContext() || !bytes || length < 100) return false;
        auto& io = ImGui::GetIO();
        // A renderer rebuild can reuse the previous ImGui context.
        for (const auto& source : io.Fonts->Sources)
        {
            if (source.FontData == bytes && source.FontDataSize == length && source.DstFont)
            {
                io.FontDefault = source.DstFont;
                return true;
            }
        }
        ImFontConfig cfg{};
        cfg.FontDataOwnedByAtlas = false;
        auto* font = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(bytes),
            length, Detail::prefs.fontSize, &cfg);
        if (!font) return false;
        io.FontDefault = font;
        return true;
    }

    bool IsMenuVisible() noexcept { return visible; }
    void SetMenuVisible(bool value) noexcept { visible = value; }

    namespace UI
    {
        void RendererReady()
        {
            if (active) return;
            active = true;
            opacity = 0;
            failed = false;
            Invoke(App::OnInitialize, "App::OnInitialize threw. Callbacks paused until reinitialization.");
        }

        void RendererStopping()
        {
            if (!active) return;
            active = false;
            Invoke(App::OnShutdown, "App::OnShutdown threw during cleanup.");
        }

        bool FinishFrame()
        {
            if (active && !failed)
            {
                Invoke(App::OnRender, "App::OnRender threw. Callbacks paused until reinitialization.");
                if (visible && !failed)
                {
                    opacity += ImGui::GetIO().DeltaTime * 7.0f;
                    if (opacity > 1 || !Detail::prefs.animate) opacity = 1;
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * opacity);
                    const float size = effectiveScale;
                    ImGui::SetNextWindowSizeConstraints(ImVec2(320 * size, 180 * size), ImVec2(4096, 4096));
#if USE_NOVA_UI
                    ImGui::SetNextWindowSize(ImVec2(440 * size, 320 * size), ImGuiCond_FirstUseEver);
                    const auto& style = ImGui::GetStyle();
                    const float edge = style.WindowBorderSize;
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(edge, edge));
                    const bool open = ImGui::Begin("Basic Graphics Hook", nullptr,
                        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar |
                        ImGuiWindowFlags_NoScrollWithMouse);
                    ImGui::PopStyleVar();
                    if (open)
                    {
                        Nova::TitleBarConfig bar;
                        bar.Title = "Basic Graphics Hook";
                        bar.ShowMinimize = bar.ShowMaximize = false;
                        bar.Height = 44;
                        bar.ButtonDiameter = 17;
                        bar.ButtonSpacing = 11;
                        bar.Padding = style.WindowPadding.x / size;
                        bar.TopRounding = style.WindowRounding > edge ? style.WindowRounding - edge : 0;
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, 0));
                        const auto result = Nova::TitleBar("##novaTitle", bar, GetNovaTheme());
                        ImGui::PopStyleVar();
                        if (result.Action == Nova::WindowAction::Close) visible = false;
                        // Scroll the padded contents independently of the title bar.
                        if (ImGui::BeginChild("##novaContent", ImVec2(0, 0),
                            ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground))
                        {
                            Invoke(App::OnMenu, "App::OnMenu threw. Callbacks paused until reinitialization.");
                            if (!failed) AppearancePanel();
                        }
                        ImGui::EndChild();
#else
                    ImGui::SetNextWindowSize(ImVec2(390 * size, 250 * size), ImGuiCond_FirstUseEver);
                    if (ImGui::Begin("Basic Graphics Hook", &visible))
                    {
                        Invoke(App::OnMenu, "App::OnMenu threw. Callbacks paused until reinitialization.");
                        if (!failed) AppearancePanel();
#endif
                    }
                    ImGui::End();
                    ImGui::PopStyleVar();
                }
            }

            if (!visible) opacity = 0;
            ImGui::Render();
            const auto* data = ImGui::GetDrawData();
            return data && data->TotalVtxCount > 0;
        }
    }
}
#else
namespace GraphicsHooks
{
    bool UseEmbeddedFont(const unsigned char*, int) { return false; }
    bool IsMenuVisible() noexcept { return false; }
    void SetMenuVisible(bool) noexcept {}
    namespace UI
    {
        void RendererReady() {}
        void RendererStopping() {}
        bool FinishFrame() { return false; }
    }
}
#endif
