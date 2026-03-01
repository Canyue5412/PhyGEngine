#pragma once
#define VULKAN_HPP_NO_CONSTRUCTORS

#if !defined(VULKAN_HPP_DISPATCH_LOADER_DYNAMIC)
#   define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
#endif

#include <vulkan/vulkan.hpp>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <set>
#include <algorithm>

namespace phy::render {

    struct QueueFamilyIndices {
        uint32_t graphicsFamily;
        uint32_t presentFamily;
        bool graphicsFound = false;
        bool presentFound = false;

        bool isComplete() const { return graphicsFound && presentFound; }
    };

    class VulkanContext {
    public:
        static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

        bool initialize(GLFWwindow* window);
        void shutdown();

        void beginFrame();
        void endFrame();

        // Getters
        vk::Device getDevice() const { return device_.get(); }
        vk::PhysicalDevice getPhysicalDevice() const { return physicalDevice_; }
        vk::CommandPool getCommandPool() const { return commandPool_.get(); }
        vk::Queue getGraphicsQueue() const { return graphicsQueue_; }
        vk::Queue getPresentQueue() const { return presentQueue_; }
        vk::CommandBuffer getCurrentCommandBuffer() const { return commandBuffers_[currentFrame_].get(); }
        vk::RenderPass getRenderPass() const { return renderPass_.get(); }
        vk::Extent2D getSwapchainExtent() const { return swapchainExtent_; }
        uint32_t getCurrentImageIndex() const { return currentImageIndex_; }

    private:
        GLFWwindow* window_ = nullptr;

        vk::detail::DynamicLoader dl_;
        vk::UniqueInstance instance_;
        vk::UniqueDebugUtilsMessengerEXT debugMessenger_;
        vk::UniqueSurfaceKHR surface_;

        vk::PhysicalDevice physicalDevice_;
        vk::UniqueDevice device_;

        vk::Queue graphicsQueue_;
        vk::Queue presentQueue_;

        vk::UniqueSwapchainKHR swapchain_;
        std::vector<vk::Image> swapchainImages_;
        std::vector<vk::UniqueImageView> swapchainImageViews_;
        vk::Format swapchainImageFormat_;
        vk::Extent2D swapchainExtent_;

        vk::UniqueRenderPass renderPass_;
        std::vector<vk::UniqueFramebuffer> framebuffers_;

        vk::UniqueCommandPool commandPool_;
        std::vector<vk::UniqueCommandBuffer> commandBuffers_;

        std::vector<vk::UniqueSemaphore> imageAvailableSemaphores_;
        std::vector<vk::UniqueSemaphore> renderFinishedSemaphores_;
        std::vector<vk::UniqueFence> inFlightFences_;

        uint32_t currentFrame_ = 0;
        uint32_t currentImageIndex_ = 0;

        // Helper methods
        bool createInstance();
        bool createSurface();
        bool pickPhysicalDevice();
        bool createLogicalDevice();
        bool createSwapchain();
        bool createImageViews();
        bool createRenderPass();
        bool createFramebuffers();
        bool createCommandPool();
        bool createCommandBuffers();
        bool createSyncObjects();

        QueueFamilyIndices findQueueFamilies(vk::PhysicalDevice device);
        bool checkDeviceExtensionSupport(vk::PhysicalDevice device);
    };

} // namespace phy::render