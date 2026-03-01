#pragma once
#include "VulkanContext.hpp"
#include "VulkanPipeline.hpp"
#include "VulkanBuffer.hpp"
#include "VulkanDescriptors.hpp"
#include "physics/RigidBody.hpp"
#include "core/Types.hpp"
#include "Mesh.hpp"
#include <vector>

namespace phy::render {

    class Renderer {
    public:
        bool Initialize(GLFWwindow* window);
        void Shutdown();

        void BeginFrame();
        void RenderBody(const RigidBody& body,uint32_t index);  // Placeholder
		void RenderBodies(const std::vector<RigidBody*>& bodies); // Placeholder
        void EndFrame();

        bool ShouldClose() const;

    private:
        GLFWwindow* window_ = nullptr;
        VulkanContext context_;

		VulkanPipeline pipeline_;
		VulkanDescriptors descriptors_;
		VulkanBuffer vertexBuffer_;
        VulkanBuffer indexBuffer_;
		Mesh mesh_;

        Mesh sphereMesh_;
        Mesh boxMesh_;
        Mesh planeMesh_;

        VulkanBuffer sphereVertexBuffer_;
        VulkanBuffer sphereIndexBuffer_;
        VulkanBuffer planeVertexBuffer_;
        VulkanBuffer planeIndexBuffer_;

		float fov_ = 45.0f;
		float near_ = 0.1f;
		float far_ = 100.0f;

        bool CreateGraphicsPipeline();
		bool CreateBuffer(const Mesh& mesh, VulkanBuffer& vertexBuf, VulkanBuffer& indexBuf);
		bool CreateBuffers();
		void UpdateMVP(uint32_t index, const RigidBody& body); 
    };

} // namespace phy::render