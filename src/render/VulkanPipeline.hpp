#pragma once
#include "VulkanContext.hpp"
#include <vector>
#include <string>

namespace phy::render {

    struct PipelineConfig {
        std::string vertShaderPath;
        std::string fragShaderPath;
        vk::VertexInputBindingDescription vertexBinding;
        std::vector<vk::VertexInputAttributeDescription> vertexAttributes;
        vk::PrimitiveTopology topology = vk::PrimitiveTopology::eTriangleList;
        bool enableDepthTest = false;
    };

    class VulkanPipeline {
    public:
        //bool Initialize(VulkanContext& context, const PipelineConfig& config);
        bool Initialize(VulkanContext& context, const PipelineConfig& config, vk::DescriptorSetLayout descriptorSetLayout);
        void Shutdown();

        void Bind(vk::CommandBuffer cmd);
        void SetViewport(vk::CommandBuffer cmd, vk::Extent2D extent);
        void SetScissor(vk::CommandBuffer cmd, vk::Extent2D extent);

        vk::PipelineLayout GetLayout() const { return pipelineLayout_.get(); }

    private:
        vk::Device device_;
        vk::UniquePipelineLayout pipelineLayout_;
        vk::UniquePipeline graphicsPipeline_;

        static std::vector<char> ReadFile(const std::string& filename);
        vk::UniqueShaderModule CreateShaderModule(const std::vector<char>& code);
    };

} // namespace phy::render