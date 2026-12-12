#include "Core/HookSupport.hpp"
#include "Core/Log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <MinHook.h>

namespace GraphicsHooks::HookSupport
{
    bool Create(void* target, void* replacement, void** original)
    {
        if (target == nullptr || replacement == nullptr || original == nullptr)
        {
            Log::Write("Invalid hook parameters.");
            return false;
        }

        const MH_STATUS status = MH_CreateHook(target, replacement, original);

        if (status != MH_OK)
        {
            Log::Write(MH_StatusToString(status));
            return false;
        }

        return true;
    }

    DummyWindow::DummyWindow()
    {
        constexpr wchar_t windowClass[] = L"GraphicsHookTemplate_DummyWindow";
        const HINSTANCE instance = GetModuleHandleW(nullptr);

        WNDCLASSW windowClassInfo{};
        windowClassInfo.lpfnWndProc = DefWindowProcW;
        windowClassInfo.hInstance = instance;
        windowClassInfo.lpszClassName = windowClass;

        if (RegisterClassW(&windowClassInfo) == 0 &&
            GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        {
            Log::Write("Could not register the temporary window class.");
            return;
        }

        window_ = CreateWindowExW(
            0,
            windowClass,
            L"GraphicsHookTemplate temporary window",
            WS_OVERLAPPEDWINDOW,
            0,
            0,
            64,
            64,
            nullptr,
            nullptr,
            instance,
            nullptr
        );

        if (window_ == nullptr)
        {
            Log::Write("Could not create the temporary window.");
        }
    }

    DummyWindow::~DummyWindow()
    {
        if (window_ != nullptr)
        {
            DestroyWindow(static_cast<HWND>(window_));
        }
    }

    void* DummyWindow::Handle() const
    {
        return window_;
    }
}
