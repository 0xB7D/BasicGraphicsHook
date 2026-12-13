#pragma once
#include "Config.hpp"
#include "Appearance.hpp"
#if ENABLE_IMGUI && USE_NOVA_UI
#include <nova/nova.hpp>
namespace GraphicsHooks
{
    struct WindowOptions
    {
        Nova::TitleBarConfig Bar = []
        {
            Nova::TitleBarConfig bar;
            bar.Title = "Basic Graphics Hook";
            bar.ShowMinimize = bar.ShowMaximize = false;
            bar.ButtonDiameter = 17;
            bar.ButtonSpacing = 11;
            bar.Height = 44;
            bar.Padding = -1; // match theme
            return bar;
        }();
        bool SmoothScrolling = false;
        float ScrollSeconds = .15f;
        bool AnimateWindow = true;
        bool Shadow = false;
        float ShadowSpread = 14;
        ImVec4 ShadowColor{0,0,0,.4f};
    };
    inline WindowOptions& MenuWindow()
    {
        static WindowOptions options;
        return options;
    }
    inline Nova::Theme novaTheme{};
    inline const Nova::Theme& GetNovaTheme() noexcept { return novaTheme; }
}
#endif

#if ENABLE_IMGUI && USE_NOVA_UI
namespace Nova
{
    namespace CustomStyle
    {
        inline Theme value{};
        inline bool active = false;
        inline unsigned revision = 0;
    }
    // Apply at the next frame boundary, including the framework window.
    inline void SetTheme(const Theme& theme)
    {
        CustomStyle::value = theme;
        CustomStyle::active = true;
        ++CustomStyle::revision;
    }
    inline void ClearTheme()
    {
        CustomStyle::active = false;
        ++CustomStyle::revision;
    }
}
#endif

// Public C++ API for application code compiled into this DLL.
namespace GraphicsHooks
{
    inline constexpr const char* FrameworkVersion = BGH_VERSION;

    enum class Renderer : unsigned
    {
        Vulkan = 0, OpenGL = 1, DX9 = 9, DX10 = 10, DX11 = 11, DX12 = 12
    };

    constexpr Renderer GetRenderer() noexcept
    {
        return static_cast<Renderer>(GRAPHICS_API);
    }

    constexpr const char* RendererName() noexcept
    {
        switch (GetRenderer())
        {
        case Renderer::Vulkan: return "Vulkan";
        case Renderer::OpenGL: return "OpenGL";
        case Renderer::DX9: return "DirectX 9";
        case Renderer::DX10: return "DirectX 10";
        case Renderer::DX11: return "DirectX 11";
        case Renderer::DX12: return "DirectX 12";
        }
        return "Unknown";
    }

    // Use these on the callback thread only.
    bool IsMenuVisible() noexcept;
    void SetMenuVisible(bool visible) noexcept;

    // Call in App::OnInitialize. The embedded TTF bytes must outlive the context.
    bool UseEmbeddedFont(const unsigned char* bytes, int length);

    namespace App
    {
        // Edit App.cpp. Do not start/stop the framework from these callbacks.
        void OnInitialize(); // Renderer ready, outside an ImGui frame.
        void OnRender();     // Every drawable ImGui frame, including hidden menus.
        void OnMenu();       // Inside the open, expanded menu window.
        void OnShutdown();   // Before renderer teardown, outside an ImGui frame.
    }
}

#if ENABLE_IMGUI
#include "UI/Elements.hpp"
#include "UI/Input.hpp"
#include "UI/Drawing.hpp"
#include "UI/Fonts.hpp"
#include "UI/Icons.hpp"
namespace GraphicsHooks
{
    inline bool UIAnimationsEnabled() noexcept
    {
#if USE_NOVA_UI
        return Detail::prefs.animate && Nova::AnimationsEnabled(GetNovaTheme());
#else
        return Detail::prefs.animate;
#endif
    }

    // Optional. Call inside App::OnMenu() where the settings should appear.
    void AppearancePanel();
}
#endif

#if ENABLE_IMGUI && ENABLE_CONSOLE
#include "UI/Console.hpp"
#endif

#if ENABLE_IMGUI
#include "UI/Animation.hpp"
#include "UI/Timeline.hpp"
namespace GraphicsHooks::Animation
{
    inline void Update(Timeline& timeline)
    {
        if (!timeline.Playing()) return;
        if (UIAnimationsEnabled()) timeline.Advance(ImGui::GetIO().DeltaTime);
        else timeline.Finish();
    }

    template<class T>
    T Update(Tween<T>& state, T target, float seconds = .2f, Curve curve = Curve::InOutCubic)
    {
        return state.Advance(target, ImGui::GetIO().DeltaTime, UIAnimationsEnabled() ? seconds : 0.f, curve);
    }
}
#endif
