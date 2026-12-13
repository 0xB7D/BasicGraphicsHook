#include "Config.hpp"
#include "UI/Platform.hpp"

#if ENABLE_IMGUI
#include "UI/Menu.hpp"
#include "GraphicsHook.hpp"
#include "Core/Log.hpp"

#include "UI/Style.hpp"
#include "UI/Preferences.hpp"
#include <imgui.h>
#include <backends/imgui_impl_win32.h>

// Dear ImGui intentionally leaves this declaration disabled in its Win32 header.
// The implementation is provided by ImGuiWin32Backend.cpp.
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);

namespace GraphicsHooks::UI::Platform
{
    namespace
    {
        std::recursive_mutex renderMutex;
        HWND hostWindow = nullptr;
        WNDPROC oldWndProc = nullptr;
        bool initialized = false;
        bool dpiDirty = true;
        bool menuWasVisible = true;
        float cachedDpi = 1.0f;
        ULONGLONG nextDpiCheck = 0;

        float DisplayScale(HWND hwnd)
        {
            if (!Detail::prefs.dpi) return 1.0f;
            const auto now = GetTickCount64();
            if (dpiDirty || now >= nextDpiCheck)
            {
                cachedDpi = ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
                nextDpiCheck = now + 500;
                dpiDirty = false;
            }
            return cachedDpi;
        }

        LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
        {
            std::unique_lock lock(renderMutex);

            if (msg == WM_DPICHANGED || msg == WM_DISPLAYCHANGE)
            {
                dpiDirty = true;
            }
            if (initialized && IsMenuVisible())
            {
                ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp);
                const ImGuiIO& io = ImGui::GetIO();
                const bool mouse = (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST);
                const bool keyboard = (msg >= WM_KEYFIRST && msg <= WM_KEYLAST);

                if ((mouse && io.WantCaptureMouse) || (keyboard && io.WantCaptureKeyboard))
                {
                    return TRUE;
                }
            }

            const auto prior = oldWndProc;
            lock.unlock();
            return prior != nullptr
                ? CallWindowProcW(prior, hwnd, msg, wp, lp)
                : DefWindowProcW(hwnd, msg, wp, lp);
        }
    }

    std::recursive_mutex& Mutex()
    {
        return renderMutex;
    }

    HWND Window()
    {
        std::lock_guard lock(renderMutex);
        return hostWindow;
    }

    bool Drawable()
    {
        std::lock_guard lock(renderMutex);
        RECT area{};
        return initialized && !IsIconic(hostWindow) && GetClientRect(hostWindow, &area)
            && area.right > area.left && area.bottom > area.top;
    }

    bool CanDetach()
    {
        std::lock_guard lock(renderMutex);
        return !hostWindow || !IsWindow(hostWindow) ||
            reinterpret_cast<WNDPROC>(GetWindowLongPtrW(hostWindow, GWLP_WNDPROC)) == WindowProc;
    }

    bool Initialize(HWND hwnd)
    {
        std::lock_guard lock(renderMutex);

        if (initialized)
        {
            return hwnd == hostWindow;
        }

        if (hwnd == nullptr || !IsWindow(hwnd))
        {
            return false;
        }

        if (ImGui::GetCurrentContext())
        {
            Log::Write("ImGui: another context is active. Initialization skipped.");
            return false;
        }
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().FontDefault = ImGui::GetIO().Fonts->AddFontDefaultVector();
        if (!UI::PreferencesIO(false)) Log::Write("Appearance settings unavailable.");
        dpiDirty = true;
        UI::ApplyStyle(DisplayScale(hwnd), true);

        if (!ImGui_ImplWin32_Init(hwnd))
        {
            ImGui::DestroyContext();
            return false;
        }

        SetLastError(0);
        const LONG_PTR prior = SetWindowLongPtrW(
            hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WindowProc));

        if (prior == 0)
        {
            Log::Write("ImGui: cannot subclass host window.");
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
            return false;
        }

        oldWndProc = reinterpret_cast<WNDPROC>(prior);
        hostWindow = hwnd;
        menuWasVisible = true;
        initialized = true;
        Log::Write("ImGui initialized.");
        return true;
    }

    void BeginFrame()
    {
        // Caller holds Mutex().
        UI::ApplyStyle(DisplayScale(hostWindow));
        if (GetForegroundWindow() == GetAncestor(hostWindow, GA_ROOT) &&
            (GetAsyncKeyState(GetMenuKey()) & 1) && !IsBindingKey())
        {
            SetMenuVisible(!IsMenuVisible());
        }

        // The hidden menu receives no Win32 key-up or mouse-up messages.
        // Drop its stale state once, before NewFrame processes the next input.
        if (menuWasVisible && !IsMenuVisible())
        {
            auto& io = ImGui::GetIO();
            io.ClearEventsQueue();
            io.ClearInputKeys();
            io.ClearInputMouse();
        }
        menuWasVisible = IsMenuVisible();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
    }

    bool EndFrame()
    {
        // Caller holds Mutex().
        return UI::FinishFrame();
    }

    void Shutdown()
    {
        std::lock_guard lock(renderMutex);

        if (!initialized)
        {
            return;
        }

        if (!CanDetach() || (hostWindow && IsWindow(hostWindow) &&
            !SetWindowLongPtrW(hostWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oldWndProc))))
        {
            Log::Write("Win32: could not restore window procedure. Keep DLL loaded and retry.");
            return;
        }

        if (!UI::PreferencesIO(true)) Log::Write("Could not save appearance settings.");
        initialized = false;
        oldWndProc = nullptr;
        hostWindow = nullptr;
        SetMenuVisible(true);
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
}
#else
namespace GraphicsHooks::UI::Platform
{
    namespace
    {
        std::recursive_mutex mutex;
    }
    std::recursive_mutex& Mutex() { return mutex; }
    bool Drawable() { return false; }
    bool CanDetach() { return true; }
    HWND Window() { return nullptr; }
    bool Initialize(HWND) { return false; }
    void BeginFrame() {}
    bool EndFrame() { return false; }
    void Shutdown() {}
}
#endif
