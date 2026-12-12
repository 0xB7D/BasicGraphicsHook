#include "Config.hpp"

#if GRAPHICS_API == 12

#include "Core/Backend.hpp"
#include "Core/HookSupport.hpp"
#include "Core/Log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <atomic>
#include "UI/DX12Overlay.hpp"

namespace GraphicsHooks::Backend
{
    namespace
    {
        using Microsoft::WRL::ComPtr;
        using PresentFunction = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT);

        using ResizeFunction = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
        using ExecuteFunction = void(WINAPI*)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);
        using CreateChainFunction = HRESULT(WINAPI*)(IDXGIFactory*, IUnknown*,
            DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**);
        using CreateChainForHwndFunction = HRESULT(WINAPI*)(IDXGIFactory2*, IUnknown*, HWND,
            const DXGI_SWAP_CHAIN_DESC1*, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC*,
            IDXGIOutput*, IDXGISwapChain1**);

        using Present1Function = HRESULT(WINAPI*)(IDXGISwapChain1*, UINT, UINT,
            const DXGI_PRESENT_PARAMETERS*);
        using Resize1Function = HRESULT(WINAPI*)(IDXGISwapChain3*, UINT, UINT, UINT,
            DXGI_FORMAT, UINT, const UINT*, IUnknown* const*);

        PresentFunction originalPresent = nullptr;
        Present1Function originalPresent1 = nullptr;
        Resize1Function originalResize1 = nullptr;
        ResizeFunction originalResize = nullptr;
        ExecuteFunction originalExecute = nullptr;
        CreateChainFunction originalCreateChain = nullptr;
        CreateChainForHwndFunction originalCreateForHwnd = nullptr;
        std::atomic_bool firstFrame = false;

        HRESULT WINAPI HookedPresent(IDXGISwapChain* chain, UINT syncInterval, UINT flags)
        {
            if (!firstFrame.exchange(true))
            {
                Log::Write("Direct3D 12: first Present intercepted.");
            }

            if ((flags & DXGI_PRESENT_TEST) == 0)
            {
                Overlay::OnPresent(chain);
            }
            return originalPresent(chain, syncInterval, flags);
        }

        HRESULT WINAPI HookedPresent1(IDXGISwapChain1* chain, UINT sync,
            UINT flags, const DXGI_PRESENT_PARAMETERS* params)
        {
            if ((flags & DXGI_PRESENT_TEST) == 0)
            {
                Overlay::OnPresent(chain);
            }
            return originalPresent1(chain, sync, flags, params);
        }

        HRESULT WINAPI HookedResize1(IDXGISwapChain3* chain, UINT count,
            UINT width, UINT height, DXGI_FORMAT format, UINT flags,
            const UINT* creationNodeMask, IUnknown* const* presentQueues)
        {
            Overlay::BeforeResize(chain);
            return originalResize1(chain, count, width, height, format,
                flags, creationNodeMask, presentQueues);
        }

        HRESULT WINAPI HookedResize(IDXGISwapChain* chain, UINT count, UINT width,
            UINT height, DXGI_FORMAT format, UINT flags)
        {
            Overlay::BeforeResize(chain);
            return originalResize(chain, count, width, height, format, flags);
        }

        void WINAPI HookedExecute(ID3D12CommandQueue* queue, UINT count,
            ID3D12CommandList* const* lists)
        {
            Overlay::OnExecuteCommandLists(queue);
            originalExecute(queue, count, lists);
        }

        HRESULT WINAPI HookedCreateChain(IDXGIFactory* factory, IUnknown* queue,
            DXGI_SWAP_CHAIN_DESC* desc, IDXGISwapChain** chain)
        {
            const HRESULT result = originalCreateChain(factory, queue, desc, chain);
            if (SUCCEEDED(result) && chain && *chain)
            {
                Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue;
                if (queue && SUCCEEDED(queue->QueryInterface(IID_PPV_ARGS(commandQueue.GetAddressOf()))))
                {
                    Overlay::OnChainCreated(*chain, commandQueue.Get());
                }
            }
            return result;
        }

        HRESULT WINAPI HookedCreateForHwnd(IDXGIFactory2* factory, IUnknown* queue,
            HWND window, const DXGI_SWAP_CHAIN_DESC1* desc,
            const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fullscreen, IDXGIOutput* output,
            IDXGISwapChain1** chain)
        {
            const HRESULT result = originalCreateForHwnd(
                factory, queue, window, desc, fullscreen, output, chain);
            if (SUCCEEDED(result) && chain && *chain)
            {
                Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue;
                if (queue && SUCCEEDED(queue->QueryInterface(IID_PPV_ARGS(commandQueue.GetAddressOf()))))
                {
                    Overlay::OnChainCreated(*chain, commandQueue.Get());
                }
            }
            return result;
        }
    }

    bool Install()
    {
        HookSupport::DummyWindow window;

        if (window.Handle() == nullptr)
        {
            return false;
        }

        ComPtr<IDXGIFactory4> factory;

        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf()))))
        {
            Log::Write("Direct3D 12: DXGI factory creation failed.");
            return false;
        }

        ComPtr<ID3D12Device> device;
        HRESULT result = D3D12CreateDevice(
            nullptr,
            D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(device.GetAddressOf())
        );

        if (FAILED(result))
        {
            ComPtr<IDXGIAdapter> warpAdapter;

            if (SUCCEEDED(factory->EnumWarpAdapter(IID_PPV_ARGS(warpAdapter.GetAddressOf()))))
            {
                result = D3D12CreateDevice(
                    warpAdapter.Get(),
                    D3D_FEATURE_LEVEL_11_0,
                    IID_PPV_ARGS(device.GetAddressOf())
                );
            }
        }

        if (FAILED(result) || !device)
        {
            Log::Write("Direct3D 12: dummy device creation failed.");
            return false;
        }

        D3D12_COMMAND_QUEUE_DESC queueDescription{};
        queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

        ComPtr<ID3D12CommandQueue> queue;

        if (FAILED(device->CreateCommandQueue(
            &queueDescription,
            IID_PPV_ARGS(queue.GetAddressOf()))))
        {
            Log::Write("Direct3D 12: dummy command queue creation failed.");
            return false;
        }

        DXGI_SWAP_CHAIN_DESC1 description{};
        description.Width = 64;
        description.Height = 64;
        description.BufferCount = 2;
        description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.SampleDesc.Count = 1;
        description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        ComPtr<IDXGISwapChain1> swapChain;

        if (FAILED(factory->CreateSwapChainForHwnd(
            queue.Get(),
            static_cast<HWND>(window.Handle()),
            &description,
            nullptr,
            nullptr,
            swapChain.GetAddressOf())))
        {
            Log::Write("Direct3D 12: dummy swap chain creation failed.");
            return false;
        }

        // DXGI IDXGISwapChain: Present=8, ResizeBuffers=13.
        void** chainVtable = *reinterpret_cast<void***>(swapChain.Get());
        void** queueVtable = *reinterpret_cast<void***>(queue.Get());
        void** factoryVtable = *reinterpret_cast<void***>(factory.Get());

        // Command queue ExecuteCommandLists=10 lets us find a queue even if a
        // swap chain existed before installing our factory creation hooks.
        const bool mainHooks = HookSupport::Create(chainVtable[8],
            reinterpret_cast<void*>(&HookedPresent),
            reinterpret_cast<void**>(&originalPresent)) &&
            HookSupport::Create(chainVtable[13],
                reinterpret_cast<void*>(&HookedResize),
                reinterpret_cast<void**>(&originalResize)) &&
            HookSupport::Create(queueVtable[10],
                reinterpret_cast<void*>(&HookedExecute),
                reinterpret_cast<void**>(&originalExecute)) &&
            HookSupport::Create(factoryVtable[10],
                reinterpret_cast<void*>(&HookedCreateChain),
                reinterpret_cast<void**>(&originalCreateChain)) &&
            HookSupport::Create(factoryVtable[15],
                reinterpret_cast<void*>(&HookedCreateForHwnd),
                reinterpret_cast<void**>(&originalCreateForHwnd));

        if (!mainHooks)
        {
            return false;
        }

        // Present1 and ResizeBuffers1 are used by DXGI flip-model chains.
        HookSupport::Create(chainVtable[22],
            reinterpret_cast<void*>(&HookedPresent1),
            reinterpret_cast<void**>(&originalPresent1));

        ComPtr<IDXGISwapChain3> chain3;
        if (SUCCEEDED(swapChain.As(&chain3)))
        {
            void** vtable3 = *reinterpret_cast<void***>(chain3.Get());
            HookSupport::Create(vtable3[39],
                reinterpret_cast<void*>(&HookedResize1),
                reinterpret_cast<void**>(&originalResize1));
        }
        return true;
    }

    void Shutdown()
    {
        Overlay::Shutdown();
    }

}

#endif // GRAPHICS_API == 12
