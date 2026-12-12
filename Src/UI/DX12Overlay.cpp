#include "Config.hpp"
#include "UI/DX12Overlay.hpp"

#if GRAPHICS_API == 12 && ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Platform.hpp"
#include "UI/Menu.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <imgui.h>
#include <backends/imgui_impl_dx12.h>

#include <mutex>
#include <vector>
#include <algorithm>

namespace GraphicsHooks::Backend::Overlay
{
    namespace
    {
        using Microsoft::WRL::ComPtr;

        struct Frame
        {
            ComPtr<ID3D12Resource> buffer;
            ComPtr<ID3D12CommandAllocator> allocator;
            UINT64 fenceValue = 0;
        };

        ComPtr<IDXGISwapChain3> activeChain;
        ComPtr<IDXGISwapChain> recordedChain;
        ComPtr<ID3D12CommandQueue> recordedQueue;
        ComPtr<ID3D12CommandQueue> observedQueue;
        ComPtr<ID3D12CommandQueue> presentQueue;
        ComPtr<ID3D12Device> device;
        ComPtr<ID3D12DescriptorHeap> rtvHeap;
        ComPtr<ID3D12DescriptorHeap> srvHeap;
        ComPtr<ID3D12GraphicsCommandList> list;
        ComPtr<ID3D12Fence> fence;
        std::vector<Frame> frames;
        DXGI_FORMAT bufferFormat = DXGI_FORMAT_UNKNOWN;
        UINT descriptorStride = 0;
        UINT64 nextFenceValue = 0;
        HANDLE fenceEvent = nullptr;
        constexpr UINT capacity = 128;
        bool used[capacity]{};

        void AllocateView(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* cpu,
            D3D12_GPU_DESCRIPTOR_HANDLE* gpu)
        {
            const UINT stride = info->Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            for (UINT i = 0; i < capacity; ++i)
            {
                if (used[i]) continue;
                used[i] = true;
                *cpu = info->SrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
                *gpu = info->SrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
                cpu->ptr += i * stride;
                gpu->ptr += i * stride;
                return;
            }
            Log::Write("DX12: ImGui descriptor heap exhausted.");
            IM_ASSERT(false);
            *cpu = {};
            *gpu = {};
        }

        void FreeView(ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpu,
            D3D12_GPU_DESCRIPTOR_HANDLE)
        {
            const auto start = info->SrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
            const UINT stride = info->Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            const auto index = (cpu.ptr - start.ptr) / stride;
            if (index < capacity) used[index] = false;
        }

        bool initialized = false;
        bool unsignaled = false;

        bool SameDevice(ID3D12CommandQueue* queue, ID3D12Device* candidate)
        {
            if (queue == nullptr || candidate == nullptr)
            {
                return false;
            }
            ComPtr<ID3D12Device> queueDevice;
            return SUCCEEDED(queue->GetDevice(IID_PPV_ARGS(queueDevice.GetAddressOf()))) &&
                queueDevice.Get() == candidate;
        }

        bool WaitForFence(UINT64 value)
        {
            if (value == 0 || !fence)
            {
                return true;
            }
            const UINT64 completed = fence->GetCompletedValue();
            if (completed == UINT64_MAX) return false;
            if (completed >= value) return true;
            if (FAILED(fence->SetEventOnCompletion(value, fenceEvent)) ||
                WaitForSingleObject(fenceEvent, 5000) != WAIT_OBJECT_0) return false;
            // A delayed event from a previous wait can wake us too early.
            const UINT64 after = fence->GetCompletedValue();
            return after != UINT64_MAX && after >= value;
        }

        bool WaitForGpu()
        {
            if (!initialized || FAILED(device->GetDeviceRemovedReason())) return true;
            if (unsignaled)
            {
                if (FAILED(presentQueue->Signal(fence.Get(), nextFenceValue))) return false;
                unsignaled = false;
            }
            return WaitForFence(nextFenceValue);
        }

        void ReleaseRenderer()
        {
            if (initialized)
            {
                if (!WaitForGpu())
                {
                    Log::Write("DX12: GPU busy. Retaining resources for a later retry.");
                    return;
                }
                UI::RendererStopping();
                ImGui_ImplDX12_Shutdown();
                initialized = false;
            }

            unsignaled = false;
            frames.clear();
            list.Reset();
            srvHeap.Reset();
            rtvHeap.Reset();
            fence.Reset();
            if (fenceEvent != nullptr)
            {
                CloseHandle(fenceEvent);
                fenceEvent = nullptr;
            }
            nextFenceValue = 0;
            bufferFormat = DXGI_FORMAT_UNKNOWN;
            activeChain.Reset();
            presentQueue.Reset();
            device.Reset();
        }

        bool Initialize(IDXGISwapChain* chain)
        {
            ComPtr<IDXGISwapChain3> chain3;
            ComPtr<ID3D12Device> renderDevice;
            DXGI_SWAP_CHAIN_DESC desc{};

            if (FAILED(chain->QueryInterface(IID_PPV_ARGS(chain3.GetAddressOf()))) ||
                FAILED(chain->GetDevice(IID_PPV_ARGS(renderDevice.GetAddressOf()))) ||
                FAILED(chain->GetDesc(&desc)) || desc.OutputWindow == nullptr ||
                desc.BufferCount < 2)
            {
                return false;
            }

            // The queue used by DXGI is preferable to any observed command queue.
            ID3D12CommandQueue* queue = nullptr;
            if (recordedChain.Get() == chain && SameDevice(recordedQueue.Get(), renderDevice.Get()))
            {
                queue = recordedQueue.Get();
            }
            else if (SameDevice(observedQueue.Get(), renderDevice.Get()))
            {
                queue = observedQueue.Get();
            }
            if (queue == nullptr || queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT)
            {
                return false;
            }

            activeChain = chain3;
            presentQueue = queue;
            device = renderDevice;
            bufferFormat = desc.BufferDesc.Format;
            frames.resize(desc.BufferCount);

            D3D12_DESCRIPTOR_HEAP_DESC rtvDesc{};
            rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            rtvDesc.NumDescriptors = desc.BufferCount;
            D3D12_DESCRIPTOR_HEAP_DESC srvDesc{};
            srvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            srvDesc.NumDescriptors = capacity;
            std::fill_n(used, capacity, false);
            srvDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

            if (FAILED(device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(rtvHeap.GetAddressOf()))) ||
                FAILED(device->CreateDescriptorHeap(&srvDesc, IID_PPV_ARGS(srvHeap.GetAddressOf()))))
            {
                ReleaseRenderer();
                return false;
            }

            descriptorStride = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
            D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
            for (UINT i = 0; i < desc.BufferCount; ++i)
            {
                if (FAILED(chain->GetBuffer(i, IID_PPV_ARGS(frames[i].buffer.GetAddressOf()))) ||
                    FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                        IID_PPV_ARGS(frames[i].allocator.GetAddressOf()))))
                {
                    ReleaseRenderer();
                    return false;
                }
                if (i == 0 && bufferFormat == DXGI_FORMAT_UNKNOWN)
                {
                    bufferFormat = frames[i].buffer->GetDesc().Format;
                }
                device->CreateRenderTargetView(frames[i].buffer.Get(), nullptr, rtv);
                rtv.ptr += descriptorStride;
            }

            if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                frames[0].allocator.Get(), nullptr, IID_PPV_ARGS(list.GetAddressOf()))) ||
                FAILED(list->Close()) ||
                FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE,
                    IID_PPV_ARGS(fence.GetAddressOf()))))
            {
                ReleaseRenderer();
                return false;
            }

            fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (fenceEvent == nullptr || !UI::Platform::Initialize(desc.OutputWindow))
            {
                ReleaseRenderer();
                return false;
            }

            ImGui_ImplDX12_InitInfo info{};
            info.Device = device.Get();
            info.CommandQueue = presentQueue.Get();
            info.NumFramesInFlight = static_cast<int>(frames.size());
            info.RTVFormat = bufferFormat;
            info.SrvDescriptorHeap = srvHeap.Get();
            info.SrvDescriptorAllocFn = AllocateView;
            info.SrvDescriptorFreeFn = FreeView;
            if (!ImGui_ImplDX12_Init(&info))
            {
                ReleaseRenderer();
                UI::Platform::Shutdown();
                return false;
            }
            initialized = true;
            UI::RendererReady();
            Log::Write("DX12 ImGui renderer initialized.");
            return true;
        }
    }

    void OnChainCreated(IDXGISwapChain* chain, ID3D12CommandQueue* queue)
    {
        if (!chain || !queue)
        {
            return;
        }
        std::lock_guard lock(UI::Platform::Mutex());
        recordedChain = chain;
        recordedQueue = queue;
    }

    void OnExecuteCommandLists(ID3D12CommandQueue* queue)
    {
        if (!queue || queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT)
        {
            return;
        }
        std::lock_guard lock(UI::Platform::Mutex());
        if (!observedQueue)
        {
            observedQueue = queue;
        }
    }

    void OnPresent(IDXGISwapChain* chain)
    {
        if (!chain)
        {
            return;
        }
        std::lock_guard lock(UI::Platform::Mutex());
        if (!initialized && !Initialize(chain))
        {
            return;
        }
        if (chain != activeChain.Get() || unsignaled || !UI::Platform::Drawable())
        {
            return;
        }

        const UINT index = activeChain->GetCurrentBackBufferIndex();
        if (index >= frames.size())
        {
            return;
        }
        ImGui_ImplDX12_NewFrame();
        UI::Platform::BeginFrame();
        if (!UI::Platform::EndFrame())
        {
            return;
        }

        Frame& frame = frames[index];
        if (!WaitForFence(frame.fenceValue) || FAILED(frame.allocator->Reset()) ||
            FAILED(list->Reset(frame.allocator.Get(), nullptr)))
        {
            return;
        }

        {
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = frame.buffer.Get();
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
            list->ResourceBarrier(1, &barrier);

            D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
            rtv.ptr += static_cast<SIZE_T>(index) * descriptorStride;
            list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
            ID3D12DescriptorHeap* heaps[] = { srvHeap.Get() };
            list->SetDescriptorHeaps(1, heaps);
            ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), list.Get());

            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
            list->ResourceBarrier(1, &barrier);
        }

        if (FAILED(list->Close()))
        {
            return;
        }
        {
            ID3D12CommandList* lists[] = { list.Get() };
            presentQueue->ExecuteCommandLists(1, lists);
            const UINT64 value = ++nextFenceValue;
            frame.fenceValue = value;
            if (FAILED(presentQueue->Signal(fence.Get(), value)))
            {
                unsignaled = true;
                Log::Write("DX12: fence signal failed. Rendering paused until resize or shutdown.");
            }
        }
    }

    void BeforeResize(IDXGISwapChain* chain)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (initialized && chain == activeChain.Get())
        {
            // Stop keeping references to the old back buffers. The UI context
            // remains; only the renderer's device objects are recreated.
            ReleaseRenderer();
        }
    }

    bool CanStop()
    {
        std::lock_guard lock(UI::Platform::Mutex());
        return WaitForGpu();
    }

    void Shutdown()
    {
        std::lock_guard lock(UI::Platform::Mutex());
        ReleaseRenderer();
        if (initialized) return;
        UI::Platform::Shutdown();
        recordedChain.Reset();
        recordedQueue.Reset();
        observedQueue.Reset();
    }
}
#elif GRAPHICS_API == 12
// The selected backend has ImGui disabled. Provide linkable no-op callbacks
// only for this API; other backends must not define these same symbols.
namespace GraphicsHooks::Backend::Overlay
{
    void OnChainCreated(IDXGISwapChain*, ID3D12CommandQueue*) {}
    void OnExecuteCommandLists(ID3D12CommandQueue*) {}
    void OnPresent(IDXGISwapChain*) {}
    void BeforeResize(IDXGISwapChain*) {}
    void Shutdown() {}
}
#endif // GRAPHICS_API == 12
