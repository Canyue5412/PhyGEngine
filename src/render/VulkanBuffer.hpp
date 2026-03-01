#pragma once
#include "VulkanContext.hpp"

namespace phy::render {

    enum class BufferUsage {
        Vertex,     // GPU 本地顶点缓冲
        Index,      // GPU 本地索引缓冲
        Uniform,    // CPU 可写 Uniform 缓冲
        Staging     // CPU 可写暂存缓冲
    };

    class VulkanBuffer {
    public:
        VulkanBuffer() = default;
        ~VulkanBuffer() { Shutdown(); }

        // 禁止拷贝，允许移动
        VulkanBuffer(const VulkanBuffer&) = delete;
        VulkanBuffer& operator=(const VulkanBuffer&) = delete;
        VulkanBuffer(VulkanBuffer&& other) noexcept { *this = std::move(other); }
        VulkanBuffer& operator=(VulkanBuffer&& other) noexcept;

        bool Initialize(VulkanContext& context, vk::DeviceSize size, BufferUsage usage);
        void Shutdown();

        // 上传数据（自动处理 staging）
        void UploadData(const void* data, size_t size);
        void UploadData(VulkanContext& context, const void* data, size_t size); // 带拷贝命令版本

        // 直接映射内存（仅 HostVisible 缓冲）
        void* Map();
        void Unmap();

        // 拷贝到另一个缓冲
        void CopyTo(VulkanContext& context, VulkanBuffer& dst, vk::DeviceSize size);

        // Getters
        vk::Buffer GetBuffer() const { return buffer_.get(); }
        vk::DeviceMemory GetMemory() const { return memory_.get(); }
        vk::DeviceSize GetSize() const { return size_; }
        bool IsHostVisible() const { return isHostVisible_; }

    private:
        vk::Device device_;
        vk::PhysicalDevice physicalDevice_;
        vk::UniqueBuffer buffer_;
        vk::UniqueDeviceMemory memory_;
        vk::DeviceSize size_ = 0;
        bool isHostVisible_ = false;
        void* mappedData_ = nullptr;

        uint32_t FindMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);
        void CreateBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties);
    };

} // namespace phy::render