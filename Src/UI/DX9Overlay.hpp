#pragma once
struct IDirect3DDevice9;
namespace GraphicsHooks::Backend::Overlay
{
    void OnEndScene(IDirect3DDevice9* device);
    void BeforeReset(IDirect3DDevice9* device);
    void AfterReset(IDirect3DDevice9* device, long result);
    void Shutdown();
}
