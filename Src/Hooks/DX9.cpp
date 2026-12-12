#include "Config.hpp"

#if GRAPHICS_API == 9

#include "Core/Backend.hpp"
#include "Core/HookSupport.hpp"
#include "Core/Log.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <d3d9.h>

#include <atomic>
#include "UI/DX9Overlay.hpp"

namespace GraphicsHooks::Backend
{
    namespace
    {
        using EndSceneFunction = HRESULT(WINAPI*)(IDirect3DDevice9*);
        using ResetFunction = HRESULT(WINAPI*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
        EndSceneFunction originalEndScene = nullptr;
        ResetFunction originalReset = nullptr;
        std::atomic_bool firstFrame = false;

        HRESULT WINAPI HookedEndScene(IDirect3DDevice9* device)
        {
            if (!firstFrame.exchange(true))
            {
                Log::Write("Direct3D 9: first EndScene intercepted.");
            }
            Overlay::OnEndScene(device);
            return originalEndScene(device);
        }

        HRESULT WINAPI HookedReset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* params)
        {
            Overlay::BeforeReset(device);
            const HRESULT result = originalReset(device, params);
            Overlay::AfterReset(device, result);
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

        IDirect3D9* interface9 = Direct3DCreate9(D3D_SDK_VERSION);

        if (interface9 == nullptr)
        {
            Log::Write("Direct3D 9: Direct3DCreate9 failed.");
            return false;
        }

        D3DPRESENT_PARAMETERS parameters{};
        parameters.Windowed = TRUE;
        parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
        parameters.hDeviceWindow = static_cast<HWND>(window.Handle());
        parameters.BackBufferFormat = D3DFMT_UNKNOWN;

        IDirect3DDevice9* device = nullptr;
        const HRESULT result = interface9->CreateDevice(
            D3DADAPTER_DEFAULT,
            D3DDEVTYPE_HAL,
            static_cast<HWND>(window.Handle()),
            D3DCREATE_SOFTWARE_VERTEXPROCESSING,
            &parameters,
            &device
        );

        if (FAILED(result) || device == nullptr)
        {
            Log::Write("Direct3D 9: dummy device creation failed.");
            interface9->Release();
            return false;
        }

        // EndScene slot 42 keeps the renderer inside the application's scene.
        // Reset slot 16 invalidates default-pool ImGui resources first.
        void** vtable = *reinterpret_cast<void***>(device);
        const bool success = HookSupport::Create(
            vtable[42],
            reinterpret_cast<void*>(&HookedEndScene),
            reinterpret_cast<void**>(&originalEndScene)) &&
            HookSupport::Create(
                vtable[16],
                reinterpret_cast<void*>(&HookedReset),
                reinterpret_cast<void**>(&originalReset));

        device->Release();
        interface9->Release();
        return success;
    }

    void Shutdown()
    {
        Overlay::Shutdown();
    }

}

#endif // GRAPHICS_API == 9
