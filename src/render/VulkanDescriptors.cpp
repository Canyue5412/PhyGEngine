#include "VulkanDescriptors.hpp"

namespace phy::render {

    bool VulkanDescriptors::Initialize(VulkanContext& context, uint32_t count) {
        device_ = context.getDevice();

        // 创建描述符集布局
        vk::DescriptorSetLayoutBinding uboBinding{};
        uboBinding.binding = 0;
        uboBinding.descriptorType = vk::DescriptorType::eUniformBuffer;
        uboBinding.descriptorCount = 1;
        uboBinding.stageFlags = vk::ShaderStageFlagBits::eVertex;

        vk::DescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &uboBinding;

        try {
            setLayout_ = device_.createDescriptorSetLayoutUnique(layoutInfo);
        }
        catch (const std::exception& e) {
            std::cerr << "Failed to create descriptor set layout: " << e.what() << std::endl;
            return false;
        }

        // 创建描述符池
        vk::DescriptorPoolSize poolSize{};
        poolSize.type = vk::DescriptorType::eUniformBuffer;
        poolSize.descriptorCount = count;

        vk::DescriptorPoolCreateInfo poolInfo{};
        poolInfo.maxSets = count;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;

        try {
            pool_ = device_.createDescriptorPoolUnique(poolInfo);
        }
        catch (const std::exception& e) {
            std::cerr << "Failed to create descriptor pool: " << e.what() << std::endl;
            return false;
        }

        // 分配描述符集
        std::vector<vk::DescriptorSetLayout> layouts(count, setLayout_.get());
        vk::DescriptorSetAllocateInfo allocInfo{};
        allocInfo.descriptorPool = pool_.get();
        allocInfo.descriptorSetCount = count;
        allocInfo.pSetLayouts = layouts.data();

        try {
            sets_ = device_.allocateDescriptorSets(allocInfo);
        }
        catch (const std::exception& e) {
            std::cerr << "Failed to allocate descriptor sets: " << e.what() << std::endl;
            return false;
        }

        // 创建 Uniform 缓冲
        uniformBuffers_.resize(count);
        for (uint32_t i = 0; i < count; i++) {
            if (!uniformBuffers_[i].Initialize(context, sizeof(UniformBufferObject), BufferUsage::Uniform)) {
                return false;
            }

            // 绑定描述符
            vk::DescriptorBufferInfo bufferInfo{};
            bufferInfo.buffer = uniformBuffers_[i].GetBuffer();
            bufferInfo.offset = 0;
            bufferInfo.range = sizeof(UniformBufferObject);

            vk::WriteDescriptorSet descriptorWrite{};
            descriptorWrite.dstSet = sets_[i];
            descriptorWrite.dstBinding = 0;
            descriptorWrite.dstArrayElement = 0;
            descriptorWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
            descriptorWrite.descriptorCount = 1;
            descriptorWrite.pBufferInfo = &bufferInfo;

            device_.updateDescriptorSets(1, &descriptorWrite, 0, nullptr);
        }

        return true;
    }

    void VulkanDescriptors::Shutdown() {
        for (auto& buf : uniformBuffers_) {
            buf.Shutdown();
        }
        sets_.clear();
        pool_.reset();
        setLayout_.reset();
    }

    void VulkanDescriptors::UpdateUniformBuffer(uint32_t index, const UniformBufferObject& ubo) {
        if (index >= uniformBuffers_.size()) return;

        void* mapped = uniformBuffers_[index].Map();
        memcpy(mapped, &ubo, sizeof(ubo));
        uniformBuffers_[index].Unmap();
    }

    void VulkanDescriptors::Bind(vk::CommandBuffer cmd, vk::PipelineLayout layout, uint32_t index) {
        if (index >= sets_.size()) return;
        cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 0, 1, &sets_[index], 0, nullptr);
    }

} // namespace phy::render