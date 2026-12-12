#pragma once

namespace GraphicsHooks::HookSupport
{
    // Registers a hook with MinHook but DOES NOT enable it.
    // original receives the callable trampoline for the real function.
    bool Create(void* target, void* replacement, void** original);

    // An invisible, short-lived native window for creating test swap chains.
    // Must be destroyed on the same thread on which it was created.
    class DummyWindow final
    {
    public:
        DummyWindow();
        ~DummyWindow();

        DummyWindow(const DummyWindow&) = delete;
        DummyWindow& operator=(const DummyWindow&) = delete;

        [[nodiscard]] void* Handle() const;

    private:
        void* window_ = nullptr;
    };
}
