#pragma once

namespace GraphicsHooks::Backend
{
    // Installs the selected backend's hooks in the disabled state.
    // The manager enables all hooks only after every trampoline is ready.
    bool Install();

    // Release backend resources after hooks are disabled.
    void Shutdown();
}
