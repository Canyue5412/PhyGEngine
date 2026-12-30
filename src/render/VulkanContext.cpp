#include "VulkanContext.hpp"

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

namespace phy::render {

    bool VulkanContext::initialize(GLFWwindow* window) {
        window_ = window;

        // 初始化动态加载器
        static vk::detail::DynamicLoader dl;
        PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr = dl.getProcAddress<PFN_vkGetInstanceProcAddr>("vkGetInstanceProcAddr");
        VULKAN_HPP_DEFAULT_DISPATCHER.init(vkGetInstanceProcAddr);

        if (!createInstance()) return false;
        if (!createSurface()) return false;
        if (!pickPhysicalDevice()) return false;
        if (!createLogicalDevice()) return false;
        if (!createSwapchain()) return false;
        if (!createImageViews()) return false;
        if (!createRenderPass()) return false;
        if (!createFramebuffers()) return false;
        if (!createCommandPool()) return false;
        if (!createCommandBuffers()) return false;
        if (!createSyncObjects()) return false;

        std::cout << "VulkanContext initialized (HPP)" << std::endl;
        return true;
    }

    void VulkanContext::shutdown() {
        if (device_) {
            device_->waitIdle();
        }
        // Unique handles auto-destroy
    }

    void VulkanContext::beginFrame() {
        // Wait for previous frame
        auto waitResult = device_->waitForFences(inFlightFences_[currentFrame_].get(), VK_TRUE, UINT64_MAX);

        // Acquire next image
        auto acquireResult = device_->acquireNextImageKHR(
            swapchain_.get(), UINT64_MAX,
            imageAvailableSemaphores_[currentFrame_].get(),
            nullptr
        );

        if (acquireResult.result == vk::Result::eErrorOutOfDateKHR) {
            // TODO: Recreate swapchain
            return;
        }

        currentImageIndex_ = acquireResult.value;

        device_->resetFences(inFlightFences_[currentFrame_].get());

        // Reset and begin command buffer
        commandBuffers_[currentFrame_]->reset();

        vk::CommandBufferBeginInfo beginInfo{};
        commandBuffers_[currentFrame_]->begin(beginInfo);

        // Begin render pass
        vk::RenderPassBeginInfo renderPassInfo{};
        renderPassInfo.renderPass = renderPass_.get();
        renderPassInfo.framebuffer = framebuffers_[currentImageIndex_].get();
        renderPassInfo.renderArea.offset = vk::Offset2D{ 0, 0 };
        renderPassInfo.renderArea.extent = swapchainExtent_;

        vk::ClearValue clearColor{};
        clearColor.color = vk::ClearColorValue(std::array<float,4>{0.1f,0.1f,0.1f,0.1f});
        renderPassInfo.clearValueCount = 1;
        renderPassInfo.pClearValues = &clearColor;

        commandBuffers_[currentFrame_]->beginRenderPass(renderPassInfo, vk::SubpassContents::eInline);
    }

    void VulkanContext::endFrame() {
        commandBuffers_[currentFrame_]->endRenderPass();
        commandBuffers_[currentFrame_]->end();

        // Submit
        vk::SubmitInfo submitInfo{};

        vk::Semaphore waitSemaphores[] = { imageAvailableSemaphores_[currentFrame_].get() };
        vk::PipelineStageFlags waitStages[] = { vk::PipelineStageFlagBits::eColorAttachmentOutput };
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores;
        submitInfo.pWaitDstStageMask = waitStages;

        submitInfo.commandBufferCount = 1;
        vk::CommandBuffer cmd = commandBuffers_[currentFrame_].get();
        submitInfo.pCommandBuffers = &cmd;

        vk::Semaphore signalSemaphores[] = { renderFinishedSemaphores_[currentFrame_].get() };
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores;

        graphicsQueue_.submit(submitInfo, inFlightFences_[currentFrame_].get());

        // Present
        vk::PresentInfoKHR presentInfo{};
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSemaphores;

        vk::SwapchainKHR swapchains[] = { swapchain_.get() };
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapchains;
        presentInfo.pImageIndices = &currentImageIndex_;

        auto presentResult = presentQueue_.presentKHR(presentInfo);

        currentFrame_ = (currentFrame_ + 1) % MAX_FRAMES_IN_FLIGHT;
    }

    // Helper implementations
    bool VulkanContext::createInstance() {
        vk::ApplicationInfo appInfo{};
        appInfo.pApplicationName = "PhyGEngine";
        appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
        appInfo.apiVersion = VK_API_VERSION_1_2;

        uint32_t glfwExtensionCount = 0;
        const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

        std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

        vk::InstanceCreateInfo createInfo{};
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        createInfo.ppEnabledExtensionNames = extensions.data();

        try {
            instance_ = vk::createInstanceUnique(createInfo);
            VULKAN_HPP_DEFAULT_DISPATCHER.init(instance_.get());
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to create instance: " << err.what() << std::endl;
            return false;
        }

        return true;
    }

    bool VulkanContext::createSurface() {
        VkSurfaceKHR surface;
        if (glfwCreateWindowSurface(instance_.get(), window_, nullptr, &surface) != VK_SUCCESS) {
            return false;
        }
        surface_ = vk::UniqueSurfaceKHR(surface, instance_.get());
        return true;
    }

    bool VulkanContext::pickPhysicalDevice() {
        auto devices = instance_->enumeratePhysicalDevices();
        if (devices.empty()) {
            std::cerr << "No Vulkan devices found" << std::endl;
            return false;
        }

        // Pick first discrete GPU or first available
        for (auto& dev : devices) {
            auto props = dev.getProperties();
            if (props.deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
                physicalDevice_ = dev;
                return true;
            }
        }
        physicalDevice_ = devices[0];
        return true;
    }

    QueueFamilyIndices VulkanContext::findQueueFamilies(vk::PhysicalDevice device) {
        QueueFamilyIndices indices;

        auto queueFamilies = device.getQueueFamilyProperties();

        int i = 0;
        for (const auto& queueFamily : queueFamilies) {
            if (queueFamily.queueFlags & vk::QueueFlagBits::eGraphics) {
                indices.graphicsFamily = i;
                indices.graphicsFound = true;
            }

            auto presentSupport = device.getSurfaceSupportKHR(i, surface_.get());
            if (presentSupport) {
                indices.presentFamily = i;
                indices.presentFound = true;
            }

            if (indices.isComplete()) break;
            i++;
        }

        return indices;
    }

    bool VulkanContext::createLogicalDevice() {
        auto indices = findQueueFamilies(physicalDevice_);

        std::vector<vk::DeviceQueueCreateInfo> queueCreateInfos;
        std::set<uint32_t> uniqueQueueFamilies = { indices.graphicsFamily, indices.presentFamily };

        float queuePriority = 1.0f;
        for (uint32_t queueFamily : uniqueQueueFamilies) {
            vk::DeviceQueueCreateInfo queueCreateInfo{};
            queueCreateInfo.queueFamilyIndex = queueFamily;
            queueCreateInfo.queueCount = 1;
            queueCreateInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(queueCreateInfo);
        }

        vk::PhysicalDeviceFeatures deviceFeatures{};

        const char* deviceExtensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

        vk::DeviceCreateInfo createInfo{};
        createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.pEnabledFeatures = &deviceFeatures;
        createInfo.enabledExtensionCount = 1;
        createInfo.ppEnabledExtensionNames = deviceExtensions;

        try {
            device_ = physicalDevice_.createDeviceUnique(createInfo);
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to create device: " << err.what() << std::endl;
            return false;
        }

        graphicsQueue_ = device_->getQueue(indices.graphicsFamily, 0);
        presentQueue_ = device_->getQueue(indices.presentFamily, 0);

        return true;
    }

    bool VulkanContext::createSwapchain() {
        auto caps = physicalDevice_.getSurfaceCapabilitiesKHR(surface_.get());
        auto formats = physicalDevice_.getSurfaceFormatsKHR(surface_.get());
        auto presentModes = physicalDevice_.getSurfacePresentModesKHR(surface_.get());

        auto surfaceFormat = formats[0];
        for (auto& f : formats) {
            if (f.format == vk::Format::eB8G8R8A8Unorm &&
                f.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear) {
                surfaceFormat = f;
                break;
            }
        }

        auto presentMode = vk::PresentModeKHR::eFifo;
        for (auto& pm : presentModes) {
            if (pm == vk::PresentModeKHR::eMailbox) {
                presentMode = pm;
                break;
            }
        }

        vk::Extent2D extent = caps.currentExtent;
        if (caps.currentExtent.width == UINT32_MAX) {
            int width, height;
            glfwGetFramebufferSize(window_, &width, &height);
            extent.width = std::clamp(static_cast<uint32_t>(width),
                caps.minImageExtent.width, caps.maxImageExtent.width);
            extent.height = std::clamp(static_cast<uint32_t>(height),
                caps.minImageExtent.height, caps.maxImageExtent.height);
        }

        uint32_t imageCount = caps.minImageCount + 1;
        if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
            imageCount = caps.maxImageCount;
        }

        vk::SwapchainCreateInfoKHR createInfo{};
        createInfo.surface = surface_.get();
        createInfo.minImageCount = imageCount;
        createInfo.imageFormat = surfaceFormat.format;
        createInfo.imageColorSpace = surfaceFormat.colorSpace;
        createInfo.imageExtent = extent;
        createInfo.imageArrayLayers = 1;
        createInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;

        auto indices = findQueueFamilies(physicalDevice_);
        uint32_t queueFamilyIndices[] = { indices.graphicsFamily, indices.presentFamily };

        if (indices.graphicsFamily != indices.presentFamily) {
            createInfo.imageSharingMode = vk::SharingMode::eConcurrent;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices = queueFamilyIndices;
        }
        else {
            createInfo.imageSharingMode = vk::SharingMode::eExclusive;
        }

        createInfo.preTransform = caps.currentTransform;
        createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
        createInfo.presentMode = presentMode;
        createInfo.clipped = VK_TRUE;

        try {
            swapchain_ = device_->createSwapchainKHRUnique(createInfo);
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to create swapchain: " << err.what() << std::endl;
            return false;
        }

        swapchainImages_ = device_->getSwapchainImagesKHR(swapchain_.get());
        swapchainImageFormat_ = surfaceFormat.format;
        swapchainExtent_ = extent;

        return true;
    }

    bool VulkanContext::createImageViews() {
        swapchainImageViews_.reserve(swapchainImages_.size());

        for (auto image : swapchainImages_) {
            vk::ImageViewCreateInfo createInfo{};
            createInfo.image = image;
            createInfo.viewType = vk::ImageViewType::e2D;
            createInfo.format = swapchainImageFormat_;
            createInfo.components.r = vk::ComponentSwizzle::eIdentity;
            createInfo.components.g = vk::ComponentSwizzle::eIdentity;
            createInfo.components.b = vk::ComponentSwizzle::eIdentity;
            createInfo.components.a = vk::ComponentSwizzle::eIdentity;
            createInfo.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
            createInfo.subresourceRange.baseMipLevel = 0;
            createInfo.subresourceRange.levelCount = 1;
            createInfo.subresourceRange.baseArrayLayer = 0;
            createInfo.subresourceRange.layerCount = 1;

            swapchainImageViews_.push_back(device_->createImageViewUnique(createInfo));
        }

        return true;
    }

    bool VulkanContext::createRenderPass() {
        vk::AttachmentDescription colorAttachment{};
        colorAttachment.format = swapchainImageFormat_;
        colorAttachment.samples = vk::SampleCountFlagBits::e1;
        colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
        colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
        colorAttachment.stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
        colorAttachment.stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
        colorAttachment.initialLayout = vk::ImageLayout::eUndefined;
        colorAttachment.finalLayout = vk::ImageLayout::ePresentSrcKHR;

        vk::AttachmentReference colorAttachmentRef{};
        colorAttachmentRef.attachment = 0;
        colorAttachmentRef.layout = vk::ImageLayout::eColorAttachmentOptimal;

        vk::SubpassDescription subpass{};
        subpass.pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorAttachmentRef;

        vk::RenderPassCreateInfo renderPassInfo{};
        renderPassInfo.attachmentCount = 1;
        renderPassInfo.pAttachments = &colorAttachment;
        renderPassInfo.subpassCount = 1;
        renderPassInfo.pSubpasses = &subpass;

        try {
            renderPass_ = device_->createRenderPassUnique(renderPassInfo);
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to create render pass: " << err.what() << std::endl;
            return false;
        }

        return true;
    }

    bool VulkanContext::createFramebuffers() {
        framebuffers_.reserve(swapchainImageViews_.size());

        for (auto& imageView : swapchainImageViews_) {
            vk::ImageView attachments[] = { imageView.get() };

            vk::FramebufferCreateInfo framebufferInfo{};
            framebufferInfo.renderPass = renderPass_.get();
            framebufferInfo.attachmentCount = 1;
            framebufferInfo.pAttachments = attachments;
            framebufferInfo.width = swapchainExtent_.width;
            framebufferInfo.height = swapchainExtent_.height;
            framebufferInfo.layers = 1;

            framebuffers_.push_back(device_->createFramebufferUnique(framebufferInfo));
        }

        return true;
    }

    bool VulkanContext::createCommandPool() {
        auto indices = findQueueFamilies(physicalDevice_);

        vk::CommandPoolCreateInfo poolInfo{};
        poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
        poolInfo.queueFamilyIndex = indices.graphicsFamily;

        try {
            commandPool_ = device_->createCommandPoolUnique(poolInfo);
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to create command pool: " << err.what() << std::endl;
            return false;
        }

        return true;
    }

    bool VulkanContext::createCommandBuffers() {
        commandBuffers_.reserve(MAX_FRAMES_IN_FLIGHT);

        vk::CommandBufferAllocateInfo allocInfo{};
        allocInfo.commandPool = commandPool_.get();
        allocInfo.level = vk::CommandBufferLevel::ePrimary;
        allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

        try {
            auto buffers = device_->allocateCommandBuffersUnique(allocInfo);
            for (auto& buf : buffers) {
                commandBuffers_.push_back(std::move(buf));
            }
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to allocate command buffers: " << err.what() << std::endl;
            return false;
        }

        return true;
    }

    bool VulkanContext::createSyncObjects() {
        imageAvailableSemaphores_.reserve(MAX_FRAMES_IN_FLIGHT);
        renderFinishedSemaphores_.reserve(MAX_FRAMES_IN_FLIGHT);
        inFlightFences_.reserve(MAX_FRAMES_IN_FLIGHT);

        try {
            for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
                imageAvailableSemaphores_.push_back(device_->createSemaphoreUnique({}));
                renderFinishedSemaphores_.push_back(device_->createSemaphoreUnique({}));

                vk::FenceCreateInfo fenceInfo{};
                fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;
                inFlightFences_.push_back(device_->createFenceUnique(fenceInfo));
            }
        }
        catch (vk::SystemError& err) {
            std::cerr << "Failed to create sync objects: " << err.what() << std::endl;
            return false;
        }

        return true;
    }

} // namespace phy::render