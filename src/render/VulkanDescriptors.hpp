#pragma once
#include "VulkanContext.hpp"
#include "VulkanBuffer.hpp"
#include "core/Types.hpp"

namespace phy::render {

    struct UniformBufferObject {
        alignas(16) phy::Mat4 model;
        alignas(16) phy::Mat4 view;
        alignas(16) phy::Mat4 proj;
    };

    class VulkanDescriptors {
    public:
        bool Initialize(VulkanContext& context, uint32_t count);
        void Shutdown();

        void UpdateUniformBuffer(uint32_t index, const UniformBufferObject& ubo);
        void Bind(vk::CommandBuffer cmd, vk::PipelineLayout layout, uint32_t index);

        vk::UniqueDescriptorSetLayout GetSetLayout() const 
        {
			return vk::UniqueDescriptorSetLayout(setLayout_.get());
        }
        vk::DescriptorSetLayout GetSetLayoutRaw() const
        {
            return setLayout_.get();
        }

    private:
        vk::Device device_;
        vk::UniqueDescriptorSetLayout setLayout_;
        vk::UniqueDescriptorPool pool_;
        std::vector<vk::DescriptorSet> sets_;
        std::vector<VulkanBuffer> uniformBuffers_;
    };

} // namespace phy::render