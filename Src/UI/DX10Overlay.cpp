#include "Config.hpp"
#include "UI/DX10Overlay.hpp"

#if GRAPHICS_API == 10 && ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Platform.hpp"
#include "UI/Menu.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <d3d10_1.h>
#include <dxgi.h>
#include <wrl/client.h>

#include <imgui.h>
#include <backends/imgui_impl_dx10.h>

#include <mutex>

namespace GraphicsHooks::Backend::Overlay
{
    namespace
    {
        using Microsoft::WRL::ComPtr;
        ComPtr<IDXGISwapChain> activeChain;
        ComPtr<ID3D10Device> device;
        ComPtr<ID3D10RenderTargetView> target;
        bool initialized = false;

        bool CreateTarget(IDXGISwapChain* chain)
        {
            ComPtr<ID3D10Texture2D> buffer;
            return SUCCEEDED(chain->GetBuffer(0, IID_PPV_ARGS(buffer.GetAddressOf()))) &&
                SUCCEEDED(device->CreateRenderTargetView(
                    buffer.Get(), nullptr, target.ReleaseAndGetAddressOf()));
        }

        bool Initialize(IDXGISwapChain* chain)
        {
            DXGI_SWAP_CHAIN_DESC desc{};
            if (FAILED(chain->GetDesc(&desc)) || !desc.OutputWindow ||
                FAILED(chain->GetDevice(IID_PPV_ARGS(device.GetAddressOf()))))
            {
                return false;
            }
            if (!CreateTarget(chain) || !UI::Platform::Initialize(desc.OutputWindow))
            {
                target.Reset();
                device.Reset();
                return false;
            }
            if (!ImGui_ImplDX10_Init(device.Get()))
            {
                UI::Platform::Shutdown();
                target.Reset();
                device.Reset();
                return false;
            }
            activeChain = chain;
            initialized = true;
            UI::RendererReady();
            return true;
        }
    }

    void OnPresent(IDXGISwapChain* chain)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (!chain || (!initialized && !Initialize(chain)))
        {
            return;
        }
        if (chain != activeChain.Get() || !UI::Platform::Drawable() ||
            (!target && !CreateTarget(chain)))
        {
            return;
        }

        ImGui_ImplDX10_NewFrame();
        UI::Platform::BeginFrame();
        if (UI::Platform::EndFrame())
        {
            // OMGetRenderTargets adds one reference for each bound view.
            constexpr UINT slots = D3D10_SIMULTANEOUS_RENDER_TARGET_COUNT;
            ID3D10RenderTargetView* saved[slots]{};
            ComPtr<ID3D10DepthStencilView> depth;
            device->OMGetRenderTargets(slots, saved, depth.GetAddressOf());
            ID3D10RenderTargetView* overlay = target.Get();
            device->OMSetRenderTargets(1, &overlay, nullptr);
            ImGui_ImplDX10_RenderDrawData(ImGui::GetDrawData());
            UINT count = slots;
            while (count && !saved[count - 1]) --count;
            device->OMSetRenderTargets(count, saved, depth.Get());
            for (auto* view : saved)
            {
                if (view) view->Release();
            }
        }
    }

    void BeforeResize(IDXGISwapChain* chain)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (initialized && chain == activeChain.Get())
        {
            // The overlay restored host bindings. Drop only our own view.
            target.Reset();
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
        ImGui_ImplDX10_Shutdown();
        UI::Platform::Shutdown();
        target.Reset();
        activeChain.Reset();
        device.Reset();
        initialized = false;
    }
}
#elif GRAPHICS_API == 10
// The selected backend has ImGui disabled. Provide linkable no-op callbacks
// only for this API; other backends must not define these same symbols.
namespace GraphicsHooks::Backend::Overlay
{
    void OnPresent(IDXGISwapChain*) {}
    void BeforeResize(IDXGISwapChain*) {}
    void Shutdown() {}
}
#endif // GRAPHICS_API == 10
