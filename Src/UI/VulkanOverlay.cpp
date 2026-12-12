#include "Config.hpp"

#if GRAPHICS_API == 0
#include "UI/VulkanOverlay.hpp"
#endif

#if GRAPHICS_API == 0 && ENABLE_IMGUI
#include "Core/Log.hpp"
#include "UI/Platform.hpp"
#include "UI/Menu.hpp"

#include <imgui.h>
#include <backends/imgui_impl_vulkan.h>

#include <vector>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace GraphicsHooks::Backend::Overlay
{
    namespace
    {
        struct SwapchainDescription
        {
            VkDevice device = VK_NULL_HANDLE;
            VkSurfaceKHR surface = VK_NULL_HANDLE;
            VkFormat format = VK_FORMAT_UNDEFINED;
            VkExtent2D extent{};
            VkImageUsageFlags usage = 0;
        };

        struct Frame
        {
            VkImageView view = VK_NULL_HANDLE;
            VkFramebuffer framebuffer = VK_NULL_HANDLE;
            VkCommandPool pool = VK_NULL_HANDLE;
            VkCommandBuffer command = VK_NULL_HANDLE;
            VkFence fence = VK_NULL_HANDLE;
            VkSemaphore rendered = VK_NULL_HANDLE;
            bool submitted = false;
            std::vector<VkPipelineStageFlags> waitStages;
        };

        VkInstance instance = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkDevice device = VK_NULL_HANDLE;
        VkQueue renderQueue = VK_NULL_HANDLE;
        VkSwapchainKHR activeSwapchain = VK_NULL_HANDLE;
        VkRenderPass renderPass = VK_NULL_HANDLE;
        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
        uint32_t graphicsFamily = UINT32_MAX;
        bool initialized = false;
        std::vector<Frame> frames;
        std::unordered_map<VkSurfaceKHR, HWND> windows;
        std::unordered_map<VkSwapchainKHR, SwapchainDescription> swapchains;
        std::vector<std::pair<uint32_t, uint32_t>> requestedQueues;
        VkExtent2D activeExtent{};


        // Resolve the installed runtime rather than linking a Vulkan SDK import library.
        PFN_vkAllocateCommandBuffers vkAllocateCommandBuffers = nullptr;
        PFN_vkBeginCommandBuffer vkBeginCommandBuffer = nullptr;
        PFN_vkCmdBeginRenderPass vkCmdBeginRenderPass = nullptr;
        PFN_vkCmdEndRenderPass vkCmdEndRenderPass = nullptr;
        PFN_vkCreateCommandPool vkCreateCommandPool = nullptr;
        PFN_vkCreateDescriptorPool vkCreateDescriptorPool = nullptr;
        PFN_vkCreateFence vkCreateFence = nullptr;
        PFN_vkCreateFramebuffer vkCreateFramebuffer = nullptr;
        PFN_vkCreateImageView vkCreateImageView = nullptr;
        PFN_vkCreateRenderPass vkCreateRenderPass = nullptr;
        PFN_vkCreateSemaphore vkCreateSemaphore = nullptr;
        PFN_vkDestroyCommandPool vkDestroyCommandPool = nullptr;
        PFN_vkDestroyDescriptorPool vkDestroyDescriptorPool = nullptr;
        PFN_vkDestroyFence vkDestroyFence = nullptr;
        PFN_vkDestroyFramebuffer vkDestroyFramebuffer = nullptr;
        PFN_vkDestroyImageView vkDestroyImageView = nullptr;
        PFN_vkDestroyRenderPass vkDestroyRenderPass = nullptr;
        PFN_vkDestroySemaphore vkDestroySemaphore = nullptr;
        PFN_vkEndCommandBuffer vkEndCommandBuffer = nullptr;
        PFN_vkGetDeviceQueue vkGetDeviceQueue = nullptr;
        PFN_vkGetPhysicalDeviceQueueFamilyProperties vkGetPhysicalDeviceQueueFamilyProperties = nullptr;
        PFN_vkGetSwapchainImagesKHR vkGetSwapchainImagesKHR = nullptr;
        PFN_vkQueueSubmit vkQueueSubmit = nullptr;
        PFN_vkQueueWaitIdle vkQueueWaitIdle = nullptr;
        PFN_vkResetCommandPool vkResetCommandPool = nullptr;
        PFN_vkResetFences vkResetFences = nullptr;
        PFN_vkWaitForFences vkWaitForFences = nullptr;

        PFN_vkVoidFunction ResolveVulkan(const char* name, void*)
        {
            const HMODULE loader = GetModuleHandleW(L"vulkan-1.dll");
            if (!loader) return nullptr;

            const auto getInstance = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
                GetProcAddress(loader, "vkGetInstanceProcAddr"));
            if (getInstance && instance != VK_NULL_HANDLE)
            {
                if (const auto address = getInstance(instance, name))
                    return address;
            }
            return reinterpret_cast<PFN_vkVoidFunction>(GetProcAddress(loader, name));
        }

        bool LoadRuntimeFunctions()
        {
            vkAllocateCommandBuffers = reinterpret_cast<PFN_vkAllocateCommandBuffers>(ResolveVulkan("vkAllocateCommandBuffers", nullptr));
            if (!vkAllocateCommandBuffers) return false;
            vkBeginCommandBuffer = reinterpret_cast<PFN_vkBeginCommandBuffer>(ResolveVulkan("vkBeginCommandBuffer", nullptr));
            if (!vkBeginCommandBuffer) return false;
            vkCmdBeginRenderPass = reinterpret_cast<PFN_vkCmdBeginRenderPass>(ResolveVulkan("vkCmdBeginRenderPass", nullptr));
            if (!vkCmdBeginRenderPass) return false;
            vkCmdEndRenderPass = reinterpret_cast<PFN_vkCmdEndRenderPass>(ResolveVulkan("vkCmdEndRenderPass", nullptr));
            if (!vkCmdEndRenderPass) return false;
            vkCreateCommandPool = reinterpret_cast<PFN_vkCreateCommandPool>(ResolveVulkan("vkCreateCommandPool", nullptr));
            if (!vkCreateCommandPool) return false;
            vkCreateDescriptorPool = reinterpret_cast<PFN_vkCreateDescriptorPool>(ResolveVulkan("vkCreateDescriptorPool", nullptr));
            if (!vkCreateDescriptorPool) return false;
            vkCreateFence = reinterpret_cast<PFN_vkCreateFence>(ResolveVulkan("vkCreateFence", nullptr));
            if (!vkCreateFence) return false;
            vkCreateFramebuffer = reinterpret_cast<PFN_vkCreateFramebuffer>(ResolveVulkan("vkCreateFramebuffer", nullptr));
            if (!vkCreateFramebuffer) return false;
            vkCreateImageView = reinterpret_cast<PFN_vkCreateImageView>(ResolveVulkan("vkCreateImageView", nullptr));
            if (!vkCreateImageView) return false;
            vkCreateRenderPass = reinterpret_cast<PFN_vkCreateRenderPass>(ResolveVulkan("vkCreateRenderPass", nullptr));
            if (!vkCreateRenderPass) return false;
            vkCreateSemaphore = reinterpret_cast<PFN_vkCreateSemaphore>(ResolveVulkan("vkCreateSemaphore", nullptr));
            if (!vkCreateSemaphore) return false;
            vkDestroyCommandPool = reinterpret_cast<PFN_vkDestroyCommandPool>(ResolveVulkan("vkDestroyCommandPool", nullptr));
            if (!vkDestroyCommandPool) return false;
            vkDestroyDescriptorPool = reinterpret_cast<PFN_vkDestroyDescriptorPool>(ResolveVulkan("vkDestroyDescriptorPool", nullptr));
            if (!vkDestroyDescriptorPool) return false;
            vkDestroyFence = reinterpret_cast<PFN_vkDestroyFence>(ResolveVulkan("vkDestroyFence", nullptr));
            if (!vkDestroyFence) return false;
            vkDestroyFramebuffer = reinterpret_cast<PFN_vkDestroyFramebuffer>(ResolveVulkan("vkDestroyFramebuffer", nullptr));
            if (!vkDestroyFramebuffer) return false;
            vkDestroyImageView = reinterpret_cast<PFN_vkDestroyImageView>(ResolveVulkan("vkDestroyImageView", nullptr));
            if (!vkDestroyImageView) return false;
            vkDestroyRenderPass = reinterpret_cast<PFN_vkDestroyRenderPass>(ResolveVulkan("vkDestroyRenderPass", nullptr));
            if (!vkDestroyRenderPass) return false;
            vkDestroySemaphore = reinterpret_cast<PFN_vkDestroySemaphore>(ResolveVulkan("vkDestroySemaphore", nullptr));
            if (!vkDestroySemaphore) return false;
            vkEndCommandBuffer = reinterpret_cast<PFN_vkEndCommandBuffer>(ResolveVulkan("vkEndCommandBuffer", nullptr));
            if (!vkEndCommandBuffer) return false;
            vkGetDeviceQueue = reinterpret_cast<PFN_vkGetDeviceQueue>(ResolveVulkan("vkGetDeviceQueue", nullptr));
            if (!vkGetDeviceQueue) return false;
            vkGetPhysicalDeviceQueueFamilyProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(ResolveVulkan("vkGetPhysicalDeviceQueueFamilyProperties", nullptr));
            if (!vkGetPhysicalDeviceQueueFamilyProperties) return false;
            vkGetSwapchainImagesKHR = reinterpret_cast<PFN_vkGetSwapchainImagesKHR>(ResolveVulkan("vkGetSwapchainImagesKHR", nullptr));
            if (!vkGetSwapchainImagesKHR) return false;
            vkQueueSubmit = reinterpret_cast<PFN_vkQueueSubmit>(ResolveVulkan("vkQueueSubmit", nullptr));
            if (!vkQueueSubmit) return false;
            vkQueueWaitIdle = reinterpret_cast<PFN_vkQueueWaitIdle>(ResolveVulkan("vkQueueWaitIdle", nullptr));
            if (!vkQueueWaitIdle) return false;
            vkResetCommandPool = reinterpret_cast<PFN_vkResetCommandPool>(ResolveVulkan("vkResetCommandPool", nullptr));
            if (!vkResetCommandPool) return false;
            vkResetFences = reinterpret_cast<PFN_vkResetFences>(ResolveVulkan("vkResetFences", nullptr));
            if (!vkResetFences) return false;
            vkWaitForFences = reinterpret_cast<PFN_vkWaitForFences>(ResolveVulkan("vkWaitForFences", nullptr));
            if (!vkWaitForFences) return false;
            return ImGui_ImplVulkan_LoadFunctions(VK_API_VERSION_1_0, &ResolveVulkan);
        }

        void ReleaseRenderer()
        {
            if (device != VK_NULL_HANDLE && renderQueue != VK_NULL_HANDLE)
            {
                // Only on explicit teardown/swapchain replacement. Never wait
                // each frame, which would unnecessarily serialize rendering.
                if (vkQueueWaitIdle(renderQueue) != VK_SUCCESS)
                {
                    Log::Write("Vulkan: queue wait failed during teardown.");
                }
            }

            if (initialized)
            {
                UI::RendererStopping();
                ImGui_ImplVulkan_Shutdown();
                initialized = false;
            }

            if (device != VK_NULL_HANDLE)
            {
                for (Frame& frame : frames)
                {
                    if (frame.framebuffer != VK_NULL_HANDLE)
                    {
                        vkDestroyFramebuffer(device, frame.framebuffer, nullptr);
                    }
                    if (frame.view != VK_NULL_HANDLE)
                    {
                        vkDestroyImageView(device, frame.view, nullptr);
                    }
                    if (frame.fence != VK_NULL_HANDLE)
                    {
                        vkDestroyFence(device, frame.fence, nullptr);
                    }
                    if (frame.rendered != VK_NULL_HANDLE)
                    {
                        vkDestroySemaphore(device, frame.rendered, nullptr);
                    }
                    if (frame.pool != VK_NULL_HANDLE)
                    {
                        vkDestroyCommandPool(device, frame.pool, nullptr);
                    }
                }
                if (renderPass != VK_NULL_HANDLE)
                {
                    vkDestroyRenderPass(device, renderPass, nullptr);
                }
                if (descriptorPool != VK_NULL_HANDLE)
                {
                    vkDestroyDescriptorPool(device, descriptorPool, nullptr);
                }
            }
            frames.clear();
            renderPass = VK_NULL_HANDLE;
            descriptorPool = VK_NULL_HANDLE;
            activeSwapchain = VK_NULL_HANDLE;
            renderQueue = VK_NULL_HANDLE;
            activeExtent = {};
            graphicsFamily = UINT32_MAX;
        }

        bool FindGraphicsFamily(VkQueue queue, uint32_t& family)
        {
            if (physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE)
            {
                return false;
            }

            uint32_t count = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
            std::vector<VkQueueFamilyProperties> properties(count);
            vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, properties.data());

            for (const auto& [index, queueCount] : requestedQueues)
            {
                if (index >= count || !(properties[index].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                {
                    continue;
                }
                for (uint32_t queueIndex = 0; queueIndex < queueCount; ++queueIndex)
                {
                    VkQueue candidate = VK_NULL_HANDLE;
                    vkGetDeviceQueue(device, index, queueIndex, &candidate);
                    if (candidate == queue)
                    {
                        family = index;
                        return true;
                    }
                }
            }
            return false;
        }

        bool Initialize(VkQueue queue, VkSwapchainKHR swapchain)
        {
            const auto it = swapchains.find(swapchain);
            if (it == swapchains.end() || it->second.device != device ||
                instance == VK_NULL_HANDLE || physicalDevice == VK_NULL_HANDLE)
            {
                return false;
            }
            if (!LoadRuntimeFunctions())
            {
                Log::Write("Vulkan: required runtime functions unavailable.");
                return false;
            }
            const SwapchainDescription& desc = it->second;
            if ((desc.usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) == 0)
            {
                // This swapchain was not created for direct color-attachment
                // writes, so presenting an ImGui render pass would be invalid.
                return false;
            }
            uint32_t family = UINT32_MAX;
            if (!FindGraphicsFamily(queue, family))
            {
                // A presentation-only queue requires cross-family ownership
                // transfers, which this single-queue starter does not attempt.
                return false;
            }

            const auto hwnd = windows.find(desc.surface);
            if (hwnd == windows.end())
            {
                return false;
            }

            uint32_t count = 0;
            if (vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr) != VK_SUCCESS || count < 2)
            {
                return false;
            }
            std::vector<VkImage> images(count);
            if (vkGetSwapchainImagesKHR(device, swapchain, &count, images.data()) != VK_SUCCESS ||
                !UI::Platform::Initialize(hwnd->second))
            {
                return false;
            }

            renderQueue = queue;
            graphicsFamily = family;
            activeSwapchain = swapchain;
            activeExtent = desc.extent;
            frames.resize(count);

            VkAttachmentDescription attachment{};
            attachment.format = desc.format;
            attachment.samples = VK_SAMPLE_COUNT_1_BIT;
            attachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
            attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            attachment.initialLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
            attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

            VkAttachmentReference attachmentRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
            VkSubpassDescription subpass{};
            subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
            subpass.colorAttachmentCount = 1;
            subpass.pColorAttachments = &attachmentRef;
            VkSubpassDependency dependency{};
            dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
            dependency.dstSubpass = 0;
            dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
            dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
                VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

            VkRenderPassCreateInfo passInfo{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
            passInfo.attachmentCount = 1;
            passInfo.pAttachments = &attachment;
            passInfo.subpassCount = 1;
            passInfo.pSubpasses = &subpass;
            passInfo.dependencyCount = 1;
            passInfo.pDependencies = &dependency;
            if (vkCreateRenderPass(device, &passInfo, nullptr, &renderPass) != VK_SUCCESS)
            {
                ReleaseRenderer();
                UI::Platform::Shutdown();
                return false;
            }

            VkDescriptorPoolSize poolSizes[] = {
                {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 64},
                {VK_DESCRIPTOR_TYPE_SAMPLER, 16}
            };
            VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
            poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
            poolInfo.maxSets = 80;
            poolInfo.poolSizeCount = 2;
            poolInfo.pPoolSizes = poolSizes;
            if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
            {
                ReleaseRenderer();
                UI::Platform::Shutdown();
                return false;
            }

            for (uint32_t index = 0; index < count; ++index)
            {
                Frame& frame = frames[index];
                VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
                viewInfo.image = images[index];
                viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
                viewInfo.format = desc.format;
                viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                viewInfo.subresourceRange.levelCount = 1;
                viewInfo.subresourceRange.layerCount = 1;
                if (vkCreateImageView(device, &viewInfo, nullptr, &frame.view) != VK_SUCCESS)
                {
                    ReleaseRenderer();
                    return false;
                }

                VkFramebufferCreateInfo fbInfo{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
                fbInfo.renderPass = renderPass;
                fbInfo.attachmentCount = 1;
                fbInfo.pAttachments = &frame.view;
                fbInfo.width = desc.extent.width;
                fbInfo.height = desc.extent.height;
                fbInfo.layers = 1;
                if (vkCreateFramebuffer(device, &fbInfo, nullptr, &frame.framebuffer) != VK_SUCCESS)
                {
                    ReleaseRenderer();
                    return false;
                }

                VkCommandPoolCreateInfo commandInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
                commandInfo.queueFamilyIndex = family;
                commandInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
                if (vkCreateCommandPool(device, &commandInfo, nullptr, &frame.pool) != VK_SUCCESS)
                {
                    ReleaseRenderer();
                    return false;
                }

                VkCommandBufferAllocateInfo allocate{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
                allocate.commandPool = frame.pool;
                allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
                allocate.commandBufferCount = 1;
                if (vkAllocateCommandBuffers(device, &allocate, &frame.command) != VK_SUCCESS)
                {
                    ReleaseRenderer();
                    return false;
                }

                VkFenceCreateInfo fenceInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
                VkSemaphoreCreateInfo semaphoreInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
                if (vkCreateFence(device, &fenceInfo, nullptr, &frame.fence) != VK_SUCCESS ||
                    vkCreateSemaphore(device, &semaphoreInfo, nullptr, &frame.rendered) != VK_SUCCESS)
                {
                    ReleaseRenderer();
                    return false;
                }
            }

            ImGui_ImplVulkan_InitInfo imguiInfo{};
            imguiInfo.ApiVersion = VK_API_VERSION_1_0;
            imguiInfo.Instance = instance;
            imguiInfo.PhysicalDevice = physicalDevice;
            imguiInfo.Device = device;
            imguiInfo.QueueFamily = family;
            imguiInfo.Queue = queue;
            imguiInfo.DescriptorPool = descriptorPool;
            imguiInfo.PipelineInfoMain.RenderPass = renderPass;
            imguiInfo.MinImageCount = 2;
            imguiInfo.ImageCount = count;
            imguiInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
            if (!ImGui_ImplVulkan_Init(&imguiInfo))
            {
                ReleaseRenderer();
                UI::Platform::Shutdown();
                return false;
            }
            initialized = true;
            UI::RendererReady();
            Log::Write("Vulkan ImGui renderer initialized (graphics-capable present queue).");
            return true;
        }
    }

    void OnCreateInstance(VkInstance newInstance)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        instance = newInstance;
    }

    void OnCreateDevice(VkPhysicalDevice physical, VkDevice newDevice,
        const VkDeviceCreateInfo* createInfo)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        physicalDevice = physical;
        device = newDevice;
        requestedQueues.clear();
        for (uint32_t i = 0; i < createInfo->queueCreateInfoCount; ++i)
        {
            const VkDeviceQueueCreateInfo& q = createInfo->pQueueCreateInfos[i];
            requestedQueues.emplace_back(q.queueFamilyIndex, q.queueCount);
        }
    }

    void OnCreateSurface(VkSurfaceKHR surface, HWND hwnd)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        windows[surface] = hwnd;
    }

    void OnCreateSwapchain(VkDevice owner, VkSwapchainKHR chain,
        const VkSwapchainCreateInfoKHR* info)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        swapchains[chain] = {owner, info->surface, info->imageFormat,
            info->imageExtent, info->imageUsage};
    }

    void OnDestroySwapchain(VkSwapchainKHR chain)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (chain == activeSwapchain)
        {
            ReleaseRenderer();
            UI::Platform::Shutdown();
        }
        swapchains.erase(chain);
    }

    VkSemaphore OnPresent(VkQueue queue, const VkPresentInfoKHR* info)
    {
        if (info == nullptr || info->swapchainCount != 1 ||
            info->pSwapchains == nullptr || info->pImageIndices == nullptr)
        {
            return VK_NULL_HANDLE;
        }

        std::lock_guard lock(UI::Platform::Mutex());
        const VkSwapchainKHR chain = info->pSwapchains[0];
        if (chain == VK_NULL_HANDLE)
        {
            return VK_NULL_HANDLE;
        }
        if (initialized && (chain != activeSwapchain || queue != renderQueue))
        {
            return VK_NULL_HANDLE;
        }
        if (!initialized && !Initialize(queue, chain))
        {
            return VK_NULL_HANDLE;
        }

        const uint32_t imageIndex = info->pImageIndices[0];
        if (!UI::Platform::Drawable() || imageIndex >= frames.size() || activeExtent.width == 0 || activeExtent.height == 0)
        {
            return VK_NULL_HANDLE;
        }
        ImGui_ImplVulkan_NewFrame();
        UI::Platform::BeginFrame();
        if (!UI::Platform::EndFrame())
        {
            return VK_NULL_HANDLE;
        }

        Frame& frame = frames[imageIndex];
        if (frame.submitted)
        {
            // A busy image skips this overlay frame. Leave its fence pending.
            if (vkWaitForFences(device, 1, &frame.fence, VK_TRUE, 50000000ULL) != VK_SUCCESS)
            {
                return VK_NULL_HANDLE;
            }
            frame.submitted = false;
        }
        if (vkResetCommandPool(device, frame.pool, 0) != VK_SUCCESS)
        {
            return VK_NULL_HANDLE;
        }

        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (vkBeginCommandBuffer(frame.command, &begin) != VK_SUCCESS)
        {
            return VK_NULL_HANDLE;
        }

        VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        pass.renderPass = renderPass;
        pass.framebuffer = frame.framebuffer;
        pass.renderArea.extent = activeExtent;
        vkCmdBeginRenderPass(frame.command, &pass, VK_SUBPASS_CONTENTS_INLINE);
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), frame.command);
        vkCmdEndRenderPass(frame.command);
        if (vkEndCommandBuffer(frame.command) != VK_SUCCESS)
        {
            return VK_NULL_HANDLE;
        }

        // Consume the application's present waits exactly once, then pass a
        // replacement semaphore to vkQueuePresentKHR so the present cannot
        // start until our additional render pass is complete.
        auto& waitStages = frame.waitStages;
        waitStages.resize(info->waitSemaphoreCount, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.waitSemaphoreCount = info->waitSemaphoreCount;
        submit.pWaitSemaphores = info->pWaitSemaphores;
        submit.pWaitDstStageMask = waitStages.empty() ? nullptr : waitStages.data();
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &frame.command;
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &frame.rendered;
        if (vkResetFences(device, 1, &frame.fence) != VK_SUCCESS ||
            vkQueueSubmit(queue, 1, &submit, frame.fence) != VK_SUCCESS)
        {
            Log::Write("Vulkan: overlay submit failed; original present waits retained.");
            return VK_NULL_HANDLE;
        }
        frame.submitted = true;
        return frame.rendered;
    }

    void OnDestroyDevice(VkDevice destroyed)
    {
        std::lock_guard lock(UI::Platform::Mutex());
        if (destroyed == device)
        {
            ReleaseRenderer();
            UI::Platform::Shutdown();
            for (auto it = swapchains.begin(); it != swapchains.end();)
            {
                if (it->second.device == destroyed)
                {
                    it = swapchains.erase(it);
                }
                else
                {
                    ++it;
                }
            }
            device = VK_NULL_HANDLE;
            physicalDevice = VK_NULL_HANDLE;
            requestedQueues.clear();
        }
    }

    void Shutdown()
    {
        std::lock_guard lock(UI::Platform::Mutex());
        ReleaseRenderer();
        UI::Platform::Shutdown();
        device = VK_NULL_HANDLE;
        physicalDevice = VK_NULL_HANDLE;
        instance = VK_NULL_HANDLE;
        windows.clear();
        swapchains.clear();
        requestedQueues.clear();
    }
}
#elif GRAPHICS_API == 0
// With ENABLE_IMGUI=0, keep hook callbacks linkable as no-ops.
namespace GraphicsHooks::Backend::Overlay
{
    void OnCreateInstance(VkInstance) {}
    void OnCreateDevice(VkPhysicalDevice, VkDevice, const VkDeviceCreateInfo*) {}
    void OnCreateSurface(VkSurfaceKHR, HWND) {}
    void OnCreateSwapchain(VkDevice, VkSwapchainKHR, const VkSwapchainCreateInfoKHR*) {}
    void OnDestroySwapchain(VkSwapchainKHR) {}
    void OnDestroyDevice(VkDevice) {}
    VkSemaphore OnPresent(VkQueue, const VkPresentInfoKHR*) { return VK_NULL_HANDLE; }
    void Shutdown() {}
}
#endif // GRAPHICS_API == 0
