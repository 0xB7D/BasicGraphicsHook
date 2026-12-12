#pragma once

namespace GraphicsHooks::Manager
{
    // Thread-safe start / stop for one compile-time-selected hook backend.
    bool Start();
    bool Stop();
}
