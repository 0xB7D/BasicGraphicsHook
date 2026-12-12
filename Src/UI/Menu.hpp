#pragma once
namespace GraphicsHooks::UI
{
    // Serialized by Platform::Mutex() on all six backends.
    void RendererReady();
    void RendererStopping();
    bool FinishFrame();
}
