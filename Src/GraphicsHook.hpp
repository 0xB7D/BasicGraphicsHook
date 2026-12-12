#pragma once
#include "Config.hpp"
#include "Appearance.hpp"
#if ENABLE_IMGUI && USE_NOVA_UI
#include <nova/nova.hpp>
namespace GraphicsHooks
{
    inline Nova::Theme novaTheme{};
    inline const Nova::Theme& GetNovaTheme() noexcept { return novaTheme; }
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
