#include "VulkanBuffer.hpp"
#include <iostream>
#include <cstring>

namespace phy::render {

    VulkanBuffer& VulkanBuffer::operator=(VulkanBuffer&& other) noexcept {
        if (this != &other) {
            Shutdown();

            device_ = other.device_;
            physicalDevice_ = other.physicalDevice_;
            buffer_ = std::move(other.buffer_);
            memory_ = std::move(other.memory_);
            size_ = other.size_;
            isHostVisible_ = other.isHostVisible_;
            mappedData_ = other.mappedData_;

            other.device_ = nullptr;
            other.size_ = 0;
            other.mappedData_ = nullptr;
        }
        return *this;
    }

    bool VulkanBuffer::Initialize(VulkanContext& context, vk::DeviceSize size, BufferUsage usage) 
    {
        std::cout << "    VulkanBuffer::Initialize: size=" << size << ", usage=" << (int)usage << std::endl;
        device_ = context.getDevice();
        physicalDevice_ = context.getPhysicalDevice();
        size_ = size;

        vk::BufferUsageFlags bufferUsage;
        vk::MemoryPropertyFlags memoryProperties;

        switch (usage) {
        case BufferUsage::Vertex:
            bufferUsage = vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst;
            memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
            isHostVisible_ = false;
            break;

        case BufferUsage::Index:
            bufferUsage = vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst;
            memoryProperties = vk::MemoryPropertyFlagBits::eDeviceLocal;
            isHostVisible_ = false;
            break;

        case BufferUsage::Uniform:
            bufferUsage = vk::BufferUsageFlagBits::eUniformBuffer;
            memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible |
                vk::MemoryPropertyFlagBits::eHostCoherent;
            isHostVisible_ = true;
            break;

        case BufferUsage::Staging:
            bufferUsage = vk::BufferUsageFlagBits::eTransferSrc;
            memoryProperties = vk::MemoryPropertyFlagBits::eHostVisible |
                vk::MemoryPropertyFlagBits::eHostCoherent;
            isHostVisible_ = true;
            break;
        }

        try {
            CreateBuffer(size, bufferUsage, memoryProperties);
        }
        catch (const std::exception& e) {
            std::cerr << "VulkanBuffer::Initialize failed: " << e.what() << std::endl;
            return false;
        }

        return true;
    }

    void VulkanBuffer::Shutdown() {
        if (mappedData_ && memory_) {
            Unmap();
        }
        memory_.reset();
        buffer_.reset();
        size_ = 0;
        isHostVisible_ = false;
        device_ = nullptr;
    }

    void VulkanBuffer::CreateBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage,
        vk::MemoryPropertyFlags properties) {
        vk::BufferCreateInfo bufferInfo{};
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = vk::SharingMode::eExclusive;

        buffer_ = device_.createBufferUnique(bufferInfo);

        auto memRequirements = device_.getBufferMemoryRequirements(buffer_.get());

        vk::MemoryAllocateInfo allocInfo{};
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, properties);

        memory_ = device_.allocateMemoryUnique(allocInfo);
        device_.bindBufferMemory(buffer_.get(), memory_.get(), 0);
    }

    uint32_t VulkanBuffer::FindMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties) {
        auto memProperties = physicalDevice_.getMemoryProperties();

        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
            if ((typeFilter & (1 << i)) &&
                (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
                return i;
            }
        }

        throw std::runtime_error("Failed to find suitable memory type");
    }

    // 简单上传：直接映射（仅 HostVisible）
    void VulkanBuffer::UploadData(const void* data, size_t size) {
        if (!isHostVisible_) {
            throw std::runtime_error("Cannot upload directly to non-host-visible buffer. Use UploadData with context.");
        }

        void* mapped = Map();
        memcpy(mapped, data, size);
        Unmap();
    }

    // 完整上传：使用 Staging Buffer（支持 GPU 本地内存）
    void VulkanBuffer::UploadData(VulkanContext& context, const void* data, size_t size) {
        if (isHostVisible_) {
            // 直接上传
            UploadData(data, size);
            return;
        }

        // 需要 Staging Buffer
        VulkanBuffer staging;
        if (!staging.Initialize(context, size, BufferUsage::Staging)) {
            throw std::runtime_error("Failed to create staging buffer");
        }

        staging.UploadData(data, size);
        CopyTo(context, staging, size);

        // staging 自动销毁
    }

    void* VulkanBuffer::Map() {
        if (!isHostVisible_) {
            throw std::runtime_error("Cannot map non-host-visible buffer");
        }

        if (!mappedData_) {
            mappedData_ = device_.mapMemory(memory_.get(), 0, size_);
        }
        return mappedData_;
    }

    void VulkanBuffer::Unmap() {
        if (mappedData_) {
            device_.unmapMemory(memory_.get());
            mappedData_ = nullptr;
        }
    }

    void VulkanBuffer::CopyTo(VulkanContext& context, VulkanBuffer& src, vk::DeviceSize size) {
        // 创建临时命令缓冲
        vk::CommandBufferAllocateInfo allocInfo{};
        allocInfo.level = vk::CommandBufferLevel::ePrimary;
        allocInfo.commandPool = context.getCommandPool(); // 需要在 VulkanContext 添加
        allocInfo.commandBufferCount = 1;

        auto cmdBuffers = device_.allocateCommandBuffersUnique(allocInfo);
        auto cmd = cmdBuffers[0].get();

        vk::CommandBufferBeginInfo beginInfo{};
        beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
        cmd.begin(beginInfo);

        vk::BufferCopy copyRegion{};
        copyRegion.srcOffset = 0;
        copyRegion.dstOffset = 0;
        copyRegion.size = size;

        cmd.copyBuffer(src.GetBuffer(), buffer_.get(), 1, &copyRegion);
        cmd.end();

        // 提交
        vk::SubmitInfo submitInfo{};
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmd;

        context.getGraphicsQueue().submit(submitInfo, nullptr);
        context.getGraphicsQueue().waitIdle();
    }

} // namespace phy::render