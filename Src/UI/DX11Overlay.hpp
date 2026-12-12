#pragma once

struct IDXGISwapChain;

namespace GraphicsHooks::Backend::Overlay
{
    // Shared menu, drawn by the DX11 renderer at swap chain Present.
    void OnPresent(IDXGISwapChain* chain);
    void BeforeResize(IDXGISwapChain* chain);
    void Shutdown();
}
