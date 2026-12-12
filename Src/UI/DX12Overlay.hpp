#pragma once

struct IDXGISwapChain;
struct ID3D12CommandQueue;

namespace GraphicsHooks::Backend::Overlay
{
    // Factory interception gives us the exact queue used for a swap chain.
    void OnChainCreated(IDXGISwapChain* chain, ID3D12CommandQueue* queue);

    // Fallback for swap chains created before the hooks are installed.
    void OnExecuteCommandLists(ID3D12CommandQueue* queue);

    void OnPresent(IDXGISwapChain* chain);
    void BeforeResize(IDXGISwapChain* chain);
    bool CanStop();
    void Shutdown();
}
