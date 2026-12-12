#include "Config.hpp"

#if GRAPHICS_API == 0

#include "Core/Backend.hpp"
#include "Core/HookSupport.hpp"
#include "Core/Log.hpp"
#include "UI/VulkanOverlay.hpp"

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <atomic>
#include <cstring>


namespace GraphicsHooks::Backend
{
    namespace
    {
        // Vulkan extensions are ordinarily resolved through proc-address
        // functions, not a COM vtable. Keep separate original pointers for
        // exported loader entry points and per-device resolved dispatch calls.
        PFN_vkGetInstanceProcAddr originalGetInstanceProcAddr = nullptr;
        PFN_vkGetDeviceProcAddr originalGetDeviceProcAddr = nullptr;
        PFN_vkCreateInstance originalExportCreateInstance = nullptr;
        PFN_vkCreateDevice originalExportCreateDevice = nullptr;
        PFN_vkDestroyDevice originalExportDestroyDevice = nullptr;
        PFN_vkQueuePresentKHR originalExportPresent = nullptr;
        PFN_vkCreateSwapchainKHR originalExportCreateChain = nullptr;
        PFN_vkDestroySwapchainKHR originalExportDestroyChain = nullptr;
        PFN_vkCreateWin32SurfaceKHR originalExportCreateSurface = nullptr;

        std::atomic<PFN_vkCreateInstance> resolvedCreateInstance{nullptr};
        std::atomic<PFN_vkCreateDevice> resolvedCreateDevice{nullptr};
        std::atomic<PFN_vkDestroyDevice> resolvedDestroyDevice{nullptr};
        std::atomic<PFN_vkQueuePresentKHR> resolvedPresent{nullptr};
        std::atomic<PFN_vkCreateSwapchainKHR> resolvedCreateChain{nullptr};
        std::atomic<PFN_vkDestroySwapchainKHR> resolvedDestroyChain{nullptr};
        std::atomic<PFN_vkCreateWin32SurfaceKHR> resolvedCreateSurface{nullptr};

        void* exportCreateInstance = nullptr;
        void* exportCreateDevice = nullptr;
        void* exportDestroyDevice = nullptr;
        void* exportPresent = nullptr;
        void* exportCreateChain = nullptr;
        void* exportDestroyChain = nullptr;
        void* exportCreateSurface = nullptr;

        template<typename T>
        T SafeOriginal(T resolved, T exportTrampoline, void* exportedAddress)
        {
            // A resolved loader export may already contain our MinHook jump.
            if (reinterpret_cast<void*>(resolved) == exportedAddress && exportTrampoline)
            {
                return exportTrampoline;
            }
            return resolved ? resolved : exportTrampoline;
        }

        VkResult VKAPI_CALL HookedCreateInstance(const VkInstanceCreateInfo* info,
            const VkAllocationCallbacks* allocator, VkInstance* instance)
        {
            const auto call = SafeOriginal(resolvedCreateInstance.load(),
                originalExportCreateInstance, exportCreateInstance);
            if (!call)
            {
                return VK_ERROR_INITIALIZATION_FAILED;
            }
            const VkResult result = call(info, allocator, instance);
            if (result == VK_SUCCESS && instance && *instance)
            {
                Overlay::OnCreateInstance(*instance);
            }
            return result;
        }

        VkResult VKAPI_CALL HookedCreateDevice(VkPhysicalDevice physical,
            const VkDeviceCreateInfo* info, const VkAllocationCallbacks* allocator,
            VkDevice* device)
        {
            const auto call = SafeOriginal(resolvedCreateDevice.load(),
                originalExportCreateDevice, exportCreateDevice);
            if (!call)
            {
                return VK_ERROR_INITIALIZATION_FAILED;
            }
            const VkResult result = call(physical, info, allocator, device);
            if (result == VK_SUCCESS && info && device && *device)
            {
                Overlay::OnCreateDevice(physical, *device, info);
            }
            return result;
        }

        void VKAPI_CALL HookedDestroyDevice(VkDevice device,
            const VkAllocationCallbacks* allocator)
        {
            Overlay::OnDestroyDevice(device);
            const auto call = SafeOriginal(resolvedDestroyDevice.load(),
                originalExportDestroyDevice, exportDestroyDevice);
            if (call)
            {
                call(device, allocator);
            }
        }

        VkResult VKAPI_CALL HookedCreateWin32SurfaceKHR(VkInstance instance,
            const VkWin32SurfaceCreateInfoKHR* info, const VkAllocationCallbacks* allocator,
            VkSurfaceKHR* surface)
        {
            const auto call = SafeOriginal(resolvedCreateSurface.load(),
                originalExportCreateSurface, exportCreateSurface);
            if (!call)
            {
                return VK_ERROR_EXTENSION_NOT_PRESENT;
            }
            const VkResult result = call(instance, info, allocator, surface);
            if (result == VK_SUCCESS && info && surface && *surface)
            {
                Overlay::OnCreateSurface(*surface, info->hwnd);
            }
            return result;
        }

        VkResult VKAPI_CALL HookedCreateSwapchainKHR(VkDevice device,
            const VkSwapchainCreateInfoKHR* info, const VkAllocationCallbacks* allocator,
            VkSwapchainKHR* swapchain)
        {
            const auto call = SafeOriginal(resolvedCreateChain.load(),
                originalExportCreateChain, exportCreateChain);
            if (!call)
            {
                return VK_ERROR_EXTENSION_NOT_PRESENT;
            }
            const VkResult result = call(device, info, allocator, swapchain);
            if (result == VK_SUCCESS && info && swapchain && *swapchain)
            {
                Overlay::OnCreateSwapchain(device, *swapchain, info);
            }
            return result;
        }

        void VKAPI_CALL HookedDestroySwapchainKHR(VkDevice device, VkSwapchainKHR swapchain,
            const VkAllocationCallbacks* allocator)
        {
            Overlay::OnDestroySwapchain(swapchain);
            const auto call = SafeOriginal(resolvedDestroyChain.load(),
                originalExportDestroyChain, exportDestroyChain);
            if (call)
            {
                call(device, swapchain, allocator);
            }
        }

        VkResult VKAPI_CALL HookedQueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* info)
        {
            const auto call = SafeOriginal(resolvedPresent.load(),
                originalExportPresent, exportPresent);
            if (!call)
            {
                return VK_ERROR_INITIALIZATION_FAILED;
            }

#if ENABLE_IMGUI
            const VkSemaphore completion = Overlay::OnPresent(queue, info);
            if (completion != VK_NULL_HANDLE && info != nullptr)
            {
                VkPresentInfoKHR patched = *info;
                patched.waitSemaphoreCount = 1;
                patched.pWaitSemaphores = &completion;
                return call(queue, &patched);
            }
#endif
            return call(queue, info);
        }

        PFN_vkVoidFunction VKAPI_CALL HookedGetDeviceProcAddr(VkDevice device, const char* name)
        {
            const PFN_vkVoidFunction address = originalGetDeviceProcAddr(device, name);
            if (address == nullptr || name == nullptr)
            {
                return address;
            }

            if (std::strcmp(name, "vkQueuePresentKHR") == 0)
            {
                resolvedPresent.store(reinterpret_cast<PFN_vkQueuePresentKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedQueuePresentKHR);
            }
            if (std::strcmp(name, "vkCreateSwapchainKHR") == 0)
            {
                resolvedCreateChain.store(reinterpret_cast<PFN_vkCreateSwapchainKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedCreateSwapchainKHR);
            }
            if (std::strcmp(name, "vkDestroySwapchainKHR") == 0)
            {
                resolvedDestroyChain.store(reinterpret_cast<PFN_vkDestroySwapchainKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedDestroySwapchainKHR);
            }
            if (std::strcmp(name, "vkDestroyDevice") == 0)
            {
                resolvedDestroyDevice.store(reinterpret_cast<PFN_vkDestroyDevice>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedDestroyDevice);
            }
            return address;
        }

        PFN_vkVoidFunction VKAPI_CALL HookedGetInstanceProcAddr(VkInstance instance,
            const char* name)
        {
            const PFN_vkVoidFunction address = originalGetInstanceProcAddr(instance, name);
            if (address == nullptr || name == nullptr)
            {
                return address;
            }

            if (std::strcmp(name, "vkCreateInstance") == 0)
            {
                resolvedCreateInstance.store(reinterpret_cast<PFN_vkCreateInstance>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedCreateInstance);
            }
            if (std::strcmp(name, "vkCreateDevice") == 0)
            {
                resolvedCreateDevice.store(reinterpret_cast<PFN_vkCreateDevice>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedCreateDevice);
            }
            if (std::strcmp(name, "vkCreateWin32SurfaceKHR") == 0)
            {
                resolvedCreateSurface.store(reinterpret_cast<PFN_vkCreateWin32SurfaceKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedCreateWin32SurfaceKHR);
            }
            if (std::strcmp(name, "vkGetDeviceProcAddr") == 0)
            {
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedGetDeviceProcAddr);
            }
            if (std::strcmp(name, "vkQueuePresentKHR") == 0)
            {
                resolvedPresent.store(reinterpret_cast<PFN_vkQueuePresentKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedQueuePresentKHR);
            }
            if (std::strcmp(name, "vkCreateSwapchainKHR") == 0)
            {
                resolvedCreateChain.store(reinterpret_cast<PFN_vkCreateSwapchainKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedCreateSwapchainKHR);
            }
            if (std::strcmp(name, "vkDestroySwapchainKHR") == 0)
            {
                resolvedDestroyChain.store(reinterpret_cast<PFN_vkDestroySwapchainKHR>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedDestroySwapchainKHR);
            }
            if (std::strcmp(name, "vkDestroyDevice") == 0)
            {
                resolvedDestroyDevice.store(reinterpret_cast<PFN_vkDestroyDevice>(address));
                return reinterpret_cast<PFN_vkVoidFunction>(&HookedDestroyDevice);
            }
            return address;
        }

        // Create export hooks where the installed Vulkan loader provides them.
        // Device/instance proc-address interception covers non-exported funcs.
        bool OptionalExport(HMODULE module, const char* name, void* replacement,
            void** original, void** exported)
        {
            *exported = reinterpret_cast<void*>(GetProcAddress(module, name));
            if (*exported == nullptr)
            {
                return true;
            }
            if (!HookSupport::Create(*exported, replacement, original))
            {
                Log::Write("Vulkan: optional loader export hook failed; using proc-address interception where possible.");
                return true;
            }
            return true;
        }
    }

    bool Install()
    {
        HMODULE loader = GetModuleHandleW(L"vulkan-1.dll");
        if (loader == nullptr)
        {
            loader = LoadLibraryW(L"vulkan-1.dll");
        }
        if (loader == nullptr)
        {
            Log::Write("Vulkan loader missing.");
            return false;
        }
        const FARPROC getInstance = GetProcAddress(loader, "vkGetInstanceProcAddr");
        const FARPROC getDevice = GetProcAddress(loader, "vkGetDeviceProcAddr");
        if (!getInstance || !getDevice)
        {
            Log::Write("Vulkan loader proc address exports missing.");
            return false;
        }

        if (!HookSupport::Create(reinterpret_cast<void*>(getInstance),
            reinterpret_cast<void*>(&HookedGetInstanceProcAddr),
            reinterpret_cast<void**>(&originalGetInstanceProcAddr)) ||
            !HookSupport::Create(reinterpret_cast<void*>(getDevice),
                reinterpret_cast<void*>(&HookedGetDeviceProcAddr),
                reinterpret_cast<void**>(&originalGetDeviceProcAddr)))
        {
            return false;
        }

        return OptionalExport(loader, "vkCreateInstance", reinterpret_cast<void*>(&HookedCreateInstance),
            reinterpret_cast<void**>(&originalExportCreateInstance), &exportCreateInstance) &&
            OptionalExport(loader, "vkCreateDevice", reinterpret_cast<void*>(&HookedCreateDevice),
                reinterpret_cast<void**>(&originalExportCreateDevice), &exportCreateDevice) &&
            OptionalExport(loader, "vkDestroyDevice", reinterpret_cast<void*>(&HookedDestroyDevice),
                reinterpret_cast<void**>(&originalExportDestroyDevice), &exportDestroyDevice) &&
            OptionalExport(loader, "vkCreateWin32SurfaceKHR", reinterpret_cast<void*>(&HookedCreateWin32SurfaceKHR),
                reinterpret_cast<void**>(&originalExportCreateSurface), &exportCreateSurface) &&
            OptionalExport(loader, "vkCreateSwapchainKHR", reinterpret_cast<void*>(&HookedCreateSwapchainKHR),
                reinterpret_cast<void**>(&originalExportCreateChain), &exportCreateChain) &&
            OptionalExport(loader, "vkDestroySwapchainKHR", reinterpret_cast<void*>(&HookedDestroySwapchainKHR),
                reinterpret_cast<void**>(&originalExportDestroyChain), &exportDestroyChain) &&
            OptionalExport(loader, "vkQueuePresentKHR", reinterpret_cast<void*>(&HookedQueuePresentKHR),
                reinterpret_cast<void**>(&originalExportPresent), &exportPresent);
    }

    void Shutdown()
    {
        Overlay::Shutdown();
    }
}
#endif // GRAPHICS_API == 0
