#pragma once
struct IDXGISwapChain;
namespace GraphicsHooks::Backend::Overlay
{
    void OnPresent(IDXGISwapChain* chain);
    void BeforeResize(IDXGISwapChain* chain);
    void Shutdown();
}
