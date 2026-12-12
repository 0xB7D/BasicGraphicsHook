#include "Config.hpp"
#include "UI/DX9Overlay.hpp"

#if GRAPHICS_API == 9 && ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Platform.hpp"
#include "UI/Menu.hpp"

#include <d3d9.h>
#include <imgui.h>
#include <backends/imgui_impl_dx9.h>
#include <mutex>

namespace GraphicsHooks::Backend::Overlay
{
    namespace
    {
        IDirect3DDevice9* activeDevice = nullptr;
        bool initialized = false;
        bool resourcesInvalid = false;

        bool Initialize(IDirect3DDevice9* device)
        {
            D3DDEVICE_CREATION_PARAMETERS parameters{};
            if (FAILED(device->GetCreationParameters(&parameters)) ||
                !UI::Platform::Initialize(parameters.hFocusWindow))
            {
                return false;
            }

            if (!ImGui_ImplDX9_Init(device))
            {
                UI::Platform::Shutdown();
                return false;
            }

            activeDevice = device;
            activeDevice->AddRef();
            initialized = true;
            UI::RendererReady();
            return true;
        }
    }

    void OnEndScene(IDirect3DDevice9* device)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (!device || (!initialized && !Initialize(device)))
        {
            return;
        }
        if (device != activeDevice || resourcesInvalid || !UI::Platform::Drawable())
        {
            return;
        }

        ImGui_ImplDX9_NewFrame();
        UI::Platform::BeginFrame();
        if (UI::Platform::EndFrame())
        {
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        }
    }

    void BeforeReset(IDirect3DDevice9* device)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (initialized && device == activeDevice)
        {
            ImGui_ImplDX9_InvalidateDeviceObjects();
            resourcesInvalid = true;
        }
    }

    void AfterReset(IDirect3DDevice9* device, long result)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (SUCCEEDED(result) && initialized && activeDevice == device)
        {
            resourcesInvalid = !ImGui_ImplDX9_CreateDeviceObjects();
            if (resourcesInvalid)
            {
                Log::Write("DX9: resource recreation failed. Waiting for the next successful Reset.");
            }
        }
    }

    void Shutdown()
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (!initialized)
        {
            return;
        }
        UI::RendererStopping();
        ImGui_ImplDX9_Shutdown();
        UI::Platform::Shutdown();
        activeDevice->Release();
        activeDevice = nullptr;
        resourcesInvalid = false;
        initialized = false;
    }
}
#elif GRAPHICS_API == 9
// The selected backend has ImGui disabled. Provide linkable no-op callbacks
// only for this API; other backends must not define these same symbols.
namespace GraphicsHooks::Backend::Overlay
{
    void OnEndScene(IDirect3DDevice9*) {}
    void BeforeReset(IDirect3DDevice9*) {}
    void AfterReset(IDirect3DDevice9*, long) {}
    void Shutdown() {}
}
#endif // GRAPHICS_API == 9
