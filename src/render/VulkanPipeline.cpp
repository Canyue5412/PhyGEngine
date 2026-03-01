#include "VulkanPipeline.hpp"
#include <fstream>
#include <iostream>

namespace phy::render {
    std::vector<char> VulkanPipeline::ReadFile(const std::string& filename) {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open: " + filename);
        }
        size_t size = file.tellg();
        std::vector<char> buffer(size);
        file.seekg(0);
        file.read(buffer.data(), size);
        return buffer;
    }

    vk::UniqueShaderModule VulkanPipeline::CreateShaderModule(const std::vector<char>& code) {
        vk::ShaderModuleCreateInfo info{};
        info.codeSize = code.size();
        info.pCode = reinterpret_cast<const uint32_t*>(code.data());
        return device_.createShaderModuleUnique(info);
    }

    bool VulkanPipeline::Initialize(VulkanContext& context, const PipelineConfig& config,vk::DescriptorSetLayout descriptorSetLayout) {
        device_ = context.getDevice();

        try {
            auto vertCode = ReadFile(config.vertShaderPath);
            auto fragCode = ReadFile(config.fragShaderPath);

            auto vertModule = CreateShaderModule(vertCode);
            auto fragModule = CreateShaderModule(fragCode);

            vk::PipelineShaderStageCreateInfo stages[2];
            stages[0].stage = vk::ShaderStageFlagBits::eVertex;
            stages[0].module = vertModule.get();
            stages[0].pName = "main";
            stages[1].stage = vk::ShaderStageFlagBits::eFragment;
            stages[1].module = fragModule.get();
            stages[1].pName = "main";

            vk::PipelineVertexInputStateCreateInfo vertexInput{};
            vertexInput.vertexBindingDescriptionCount = 1;
            vertexInput.pVertexBindingDescriptions = &config.vertexBinding;
            vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(config.vertexAttributes.size());
            vertexInput.pVertexAttributeDescriptions = config.vertexAttributes.data();

            vk::PipelineInputAssemblyStateCreateInfo inputAssembly{};
            inputAssembly.topology = config.topology;

            vk::PipelineViewportStateCreateInfo viewportState{};
            viewportState.viewportCount = 1;
            viewportState.scissorCount = 1;

            vk::PipelineRasterizationStateCreateInfo rasterizer{};
            rasterizer.polygonMode = vk::PolygonMode::eFill;
            rasterizer.lineWidth = 1.0f;
            rasterizer.cullMode = vk::CullModeFlagBits::eBack;
            rasterizer.frontFace = vk::FrontFace::eClockwise;

            vk::PipelineMultisampleStateCreateInfo multisampling{};
            multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;

            vk::PipelineDepthStencilStateCreateInfo depthStencil{};
            if (config.enableDepthTest) {
                depthStencil.depthTestEnable = VK_TRUE;
                depthStencil.depthWriteEnable = VK_TRUE;
                depthStencil.depthCompareOp = vk::CompareOp::eLess;
            }

            vk::PipelineColorBlendAttachmentState colorBlend{};
            colorBlend.colorWriteMask = vk::ColorComponentFlagBits::eR |
                vk::ColorComponentFlagBits::eG |
                vk::ColorComponentFlagBits::eB |
                vk::ColorComponentFlagBits::eA;

            vk::PipelineColorBlendStateCreateInfo colorBlending{};
            colorBlending.attachmentCount = 1;
            colorBlending.pAttachments = &colorBlend;

            std::vector<vk::DynamicState> dynamicStates = {
                vk::DynamicState::eViewport,
                vk::DynamicState::eScissor
            };
            vk::PipelineDynamicStateCreateInfo dynamicState{};
            dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
            dynamicState.pDynamicStates = dynamicStates.data();

			// 创建管线布局
            vk::PipelineLayoutCreateInfo layoutInfo{};
			layoutInfo.setLayoutCount = 1;
			layoutInfo.pSetLayouts = &descriptorSetLayout;
            pipelineLayout_ = device_.createPipelineLayoutUnique(layoutInfo);

            vk::GraphicsPipelineCreateInfo pipelineInfo{};
            pipelineInfo.stageCount = 2;
            pipelineInfo.pStages = stages;
            pipelineInfo.pVertexInputState = &vertexInput;
            pipelineInfo.pInputAssemblyState = &inputAssembly;
            pipelineInfo.pViewportState = &viewportState;
            pipelineInfo.pRasterizationState = &rasterizer;
            pipelineInfo.pMultisampleState = &multisampling;
            pipelineInfo.pDepthStencilState = config.enableDepthTest ? &depthStencil : nullptr;
            pipelineInfo.pColorBlendState = &colorBlending;
            pipelineInfo.pDynamicState = &dynamicState;
            pipelineInfo.layout = pipelineLayout_.get();
            pipelineInfo.renderPass = context.getRenderPass();
            pipelineInfo.subpass = 0;

            auto result = device_.createGraphicsPipelineUnique(nullptr, pipelineInfo);
            graphicsPipeline_ = std::move(result.value);

        }
        catch (const std::exception& e) {
            std::cerr << "Pipeline creation failed: " << e.what() << std::endl;
            return false;
        }

        return true;
    }

    void VulkanPipeline::Shutdown() {
        graphicsPipeline_.reset();
        pipelineLayout_.reset();
    }

    void VulkanPipeline::Bind(vk::CommandBuffer cmd) {
        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, graphicsPipeline_.get());
    }

    void VulkanPipeline::SetViewport(vk::CommandBuffer cmd, vk::Extent2D extent) {
        vk::Viewport viewport{};
        viewport.width = static_cast<float>(extent.width);
        viewport.height = static_cast<float>(extent.height);
        viewport.maxDepth = 1.0f;
        cmd.setViewport(0, viewport);
    }

    void VulkanPipeline::SetScissor(vk::CommandBuffer cmd, vk::Extent2D extent) {
        vk::Rect2D scissor{};
        scissor.extent = extent;
        cmd.setScissor(0, scissor);
    }

} // namespace phy::render