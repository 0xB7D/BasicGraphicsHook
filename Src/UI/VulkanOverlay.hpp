#pragma once

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

namespace GraphicsHooks::Backend::Overlay
{
    // Vulkan cannot recover presentation objects from VkQueue alone. Capture
    // their creation events while the host constructs its Vulkan renderer.
    void OnCreateInstance(VkInstance instance);
    void OnCreateDevice(VkPhysicalDevice physical, VkDevice device,
        const VkDeviceCreateInfo* createInfo);
    void OnCreateSurface(VkSurfaceKHR surface, HWND hwnd);
    void OnCreateSwapchain(VkDevice device, VkSwapchainKHR swapchain,
        const VkSwapchainCreateInfoKHR* createInfo);
    void OnDestroySwapchain(VkSwapchainKHR swapchain);
    void OnDestroyDevice(VkDevice device);

    // Submit a draw pass that waits on the app's present wait semaphores.
    // A non-null semaphore replaces those waits for the real present call.
    VkSemaphore OnPresent(VkQueue queue, const VkPresentInfoKHR* presentInfo);
    void Shutdown();
}
