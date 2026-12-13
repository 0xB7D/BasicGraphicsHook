#include "GraphicsHook.hpp"
#include "UI/Menu.hpp"
#if ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Style.hpp"
#if USE_NOVA_UI
#include "UI/Window.hpp"
#endif
#include <imgui.h>

namespace GraphicsHooks
{
    namespace
    {
        float opacity = 0.0f;
        bool visible = true;
        bool active = false;
        bool failed = false;

        // Save the user's preferred size in logical units. A temporary viewport
        // restriction must not become the next preferred size.
        struct MenuBounds
        {
            ImVec2 preferred{USE_NOVA_UI ? 440.f : 390.f, USE_NOVA_UI ? 320.f : 250.f};
            ImVec2 lastSize{}, lastWork{}, lastOrigin{}, position{60,60};
            float scale = 0;
            bool forced = false;

            void Prepare(float nextScale)
            {
                const auto* vp = ImGui::GetMainViewport();
                const auto work = vp->WorkSize;
                const auto origin = vp->WorkPos;
                const ImVec2 limit{work.x > 1 ? work.x : 1, work.y > 1 ? work.y : 1};
                const ImVec2 minimum{std::fmin(320*nextScale,limit.x),std::fmin(180*nextScale,limit.y)};
                ImGui::SetNextWindowSizeConstraints(minimum,limit);
                forced = nextScale != scale || work.x != lastWork.x || work.y != lastWork.y ||
                         origin.x != lastOrigin.x || origin.y != lastOrigin.y;
                if (!forced) return;
                const ImVec2 size{std::fmin(preferred.x*nextScale,limit.x),
                                  std::fmin(preferred.y*nextScale,limit.y)};
                ImGui::SetNextWindowSize(size,scale == 0 ? ImGuiCond_FirstUseEver : ImGuiCond_Always);
                const float x = std::fmax(origin.x,std::fmin(position.x,origin.x+limit.x-size.x));
                const float y = std::fmax(origin.y,std::fmin(position.y,origin.y+limit.y-size.y));
                ImGui::SetNextWindowPos({x,y},scale == 0 ? ImGuiCond_FirstUseEver : ImGuiCond_Always);
#if USE_NOVA_UI
                auto& motion = UI::motion;
                if (motion.apply || motion.minimized || motion.maximized)
                {
                    motion.normal.Size = {preferred.x*nextScale,preferred.y*nextScale};
                    // End transitions aimed at an obsolete viewport before drawing.
                    motion.transition.Finish();
                }
#endif
                lastWork = work;
                lastOrigin = origin;
                scale = nextScale;
            }

            void Observe()
            {
                if (ImGui::IsWindowCollapsed()) return;
                const auto actual = ImGui::GetWindowSize();
                position = ImGui::GetWindowPos();
                if (!forced)
                {
                    if (actual.x != lastSize.x) preferred.x = actual.x/scale;
                    if (actual.y != lastSize.y) preferred.y = actual.y/scale;
                }
                lastSize = actual;
            }
        };
        MenuBounds bounds;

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
        if (!ImGui::GetCurrentContext() || !bytes || length <= 100) return false;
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
        if (io.Fonts->Locked) return false;
        ImFontConfig cfg{};
        cfg.FontDataOwnedByAtlas = false;
        auto* font = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(bytes),
            length, Detail::prefs.fontSize, &cfg);
        if (!font) return false;
        io.FontDefault = font;
        return true;
    }

    void AppearancePanel()
    {
        UI::AppearancePanel();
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
            Input::Detail::Restore();
#if ENABLE_CONSOLE
            // Release ImGui-owned filter buffers before a context can be destroyed.
            Nova::Detail::defaultConsole.reset();
#endif
            Elements::state = {};
            bounds = {};
#if USE_NOVA_UI
            motion = {};
            // A borrowed GPU texture belongs to the old renderer. Never free it here.
            auto& icon = MenuWindow().Bar.ApplicationIcon;
            icon.Texture = ImTextureRef{};
#endif
        }

        bool FinishFrame()
        {
            if (active && !failed)
            {
                // Menu visibility never gates application drawing or notifications.
                Invoke(App::OnRender, "App::OnRender threw. Callbacks paused until reinitialization.");
                if (visible && !failed)
                {
                    opacity += ImGui::GetIO().DeltaTime * 7.0f;
                    if (opacity > 1 || !UIAnimationsEnabled()) opacity = 1;
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * opacity);
                    const float size = effectiveScale;
                    bounds.Prepare(size);
#if USE_NOVA_UI
                    const auto& options = MenuWindow();
                    const float barHeight = std::ceil(ImMax(20.f,options.Bar.Height)*size +
                        2*ImGui::GetStyle().WindowBorderSize);
                    const auto flags = motion.Prepare(barHeight);
                    const auto& style = ImGui::GetStyle();
                    const float edge = style.WindowBorderSize;
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1,1));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(edge, edge));
                    const bool open = ImGui::Begin("Basic Graphics Hook", nullptr,
                        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar |
                        ImGuiWindowFlags_NoScrollWithMouse | flags);
                    ImGui::PopStyleVar(2);
                    if (flags == 0) bounds.Observe();
                    else if (!motion.minimized && !motion.maximized && !motion.apply)
                    {
                        bounds.lastSize = ImGui::GetWindowSize();
                        bounds.position = ImGui::GetWindowPos();
                    }
                    if (open)
                    {
                        DrawWindowShadow(options,size);
                        auto bar = options.Bar;
                        bar.Minimized = motion.minimized;
                        bar.Maximized = motion.maximized && !motion.minimized;
                        if (bar.Padding < 0) bar.Padding = style.WindowPadding.x / size;
                        bar.TopRounding = style.WindowRounding > edge ? style.WindowRounding - edge : 0;
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, 0));
                        const auto result = Nova::TitleBar("##novaTitle", bar, GetNovaTheme());
                        ImGui::PopStyleVar();
                        if (result.Action == Nova::WindowAction::Close) visible = false;
                        motion.Change(result.Action,barHeight);
                        const float reveal = motion.transition.IsRunning()
                            ? motion.transition.Sample().Opacity : (motion.minimized ? 0.f : 1.f);
                        if (reveal > 0.f && ImGui::GetWindowHeight() > barHeight + 4)
                        {
                            const bool smooth = options.SmoothScrolling && options.ScrollSeconds>0 &&
                                Nova::AnimationsEnabled(GetNovaTheme());
                            const bool moving = motion.transition.IsRunning() && reveal < 1.f;
                            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, style.Alpha * reveal);
                            const auto childFlags = ImGuiWindowFlags_NoBackground |
                                (moving ? ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoInputs : 0) |
                                (smooth ? ImGuiWindowFlags_NoScrollWithMouse : 0);
                            if (ImGui::BeginChild("##novaContent", ImVec2(0,0),
                                ImGuiChildFlags_AlwaysUseWindowPadding,childFlags))
                            {
                                if (smooth && !moving) SmoothWheel(options.ScrollSeconds);
                                Invoke(App::OnMenu, "App::OnMenu threw. Callbacks paused until reinitialization.");
                            }
                            ImGui::EndChild();
                            ImGui::PopStyleVar();
                        }
#else
                    if (ImGui::Begin("Basic Graphics Hook", &visible))
                    {
                        bounds.Observe();
                        Invoke(App::OnMenu, "App::OnMenu threw. Callbacks paused until reinitialization.");
#endif
                    }
                    ImGui::End();
                    ImGui::PopStyleVar();
                }
            }

            if (!visible) opacity = 0;
            auto& elements = Elements::state;
            if (elements.capture && (!visible || elements.lastFrame != ImGui::GetFrameCount() || ImGui::GetIO().AppFocusLost))
                elements.capture = 0;
            if (active && elements.count) Elements::DrawNotices(UIAnimationsEnabled());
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
