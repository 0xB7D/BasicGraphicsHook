#include "Config.hpp"

#if GRAPHICS_API == 10

#include "Core/Backend.hpp"
#include "Core/HookSupport.hpp"
#include "Core/Log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <d3d10_1.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <atomic>
#include "UI/DX10Overlay.hpp"

namespace GraphicsHooks::Backend
{
    namespace
    {
        using Microsoft::WRL::ComPtr;
        using PresentFunction = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT);

        using ResizeFunction = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
        using Present1Function = HRESULT(WINAPI*)(IDXGISwapChain1*, UINT, UINT,
            const DXGI_PRESENT_PARAMETERS*);
        PresentFunction originalPresent = nullptr;
        Present1Function originalPresent1 = nullptr;
        ResizeFunction originalResize = nullptr;
        std::atomic_bool firstFrame = false;

        HRESULT WINAPI HookedPresent(IDXGISwapChain* chain, UINT syncInterval, UINT flags)
        {
            if (!firstFrame.exchange(true))
            {
                Log::Write("Direct3D 10: first Present intercepted.");
            }

            if ((flags & DXGI_PRESENT_TEST) == 0)
            {
                Overlay::OnPresent(chain);
            }
            return originalPresent(chain, syncInterval, flags);
        }

        HRESULT WINAPI HookedPresent1(IDXGISwapChain1* chain, UINT sync, UINT flags,
            const DXGI_PRESENT_PARAMETERS* params)
        {
            if ((flags & DXGI_PRESENT_TEST) == 0)
            {
                Overlay::OnPresent(chain);
            }
            return originalPresent1(chain, sync, flags, params);
        }

        HRESULT WINAPI HookedResizeBuffers(IDXGISwapChain* chain, UINT count, UINT width,
            UINT height, DXGI_FORMAT format, UINT flags)
        {
            Overlay::BeforeResize(chain);
            return originalResize(chain, count, width, height, format, flags);
        }
    }

    bool Install()
    {
        HookSupport::DummyWindow window;

        if (window.Handle() == nullptr)
        {
            return false;
        }

        DXGI_SWAP_CHAIN_DESC description{};
        description.BufferCount = 2;
        description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.OutputWindow = static_cast<HWND>(window.Handle());
        description.SampleDesc.Count = 1;
        description.Windowed = TRUE;
        description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        ComPtr<IDXGISwapChain> swapChain;
        ComPtr<ID3D10Device> device;

        HRESULT result = D3D10CreateDeviceAndSwapChain(
            nullptr,
            D3D10_DRIVER_TYPE_HARDWARE,
            nullptr,
            0,
            D3D10_SDK_VERSION,
            &description,
            swapChain.GetAddressOf(),
            device.GetAddressOf()
        );

        if (FAILED(result))
        {
            result = D3D10CreateDeviceAndSwapChain(
                nullptr,
                D3D10_DRIVER_TYPE_WARP,
                nullptr,
                0,
                D3D10_SDK_VERSION,
                &description,
                swapChain.GetAddressOf(),
                device.GetAddressOf()
            );
        }

        if (FAILED(result) || !swapChain)
        {
            Log::Write("Direct3D 10: dummy swap chain creation failed.");
            return false;
        }

        // IDXGISwapChain vtable slot 8 is Present.
        void** vtable = *reinterpret_cast<void***>(swapChain.Get());
        const bool mainHooks = HookSupport::Create(
            vtable[8],
            reinterpret_cast<void*>(&HookedPresent),
            reinterpret_cast<void**>(&originalPresent)) &&
            HookSupport::Create(
                vtable[13],
                reinterpret_cast<void*>(&HookedResizeBuffers),
                reinterpret_cast<void**>(&originalResize));

        if (!mainHooks)
        {
            return false;
        }

        // Present1 is used by some DXGI 1.2+ flip-model applications.
        ComPtr<IDXGISwapChain1> chain1;
        if (SUCCEEDED(swapChain.As(&chain1)))
        {
            void** vtable1 = *reinterpret_cast<void***>(chain1.Get());
            HookSupport::Create(vtable1[22],
                reinterpret_cast<void*>(&HookedPresent1),
                reinterpret_cast<void**>(&originalPresent1));
        }
        return true;
    }

    void Shutdown()
    {
        Overlay::Shutdown();
    }

}

#endif // GRAPHICS_API == 10
