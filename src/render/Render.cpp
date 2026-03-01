#include "Render.hpp"
#include <iostream>

namespace phy::render
{
	bool Renderer::Initialize(GLFWwindow* window)
	{
		window_ = window;
		std::cout << "Initializing VulkanContext..." << std::endl;
		if (!context_.initialize(window))
		{
			std::cerr << "VulkanContext failed" << std::endl;
			return false;
		}
			
		std::cout << "VulkanContext OK" << std::endl;

		// 先初始化描述符
		std::cout << "Initializing Descriptors..." << std::endl;
		if (!descriptors_.Initialize(context_, VulkanContext::MAX_FRAMES_IN_FLIGHT))
		{
			std::cerr << "Descriptors failed" << std::endl;
			return false;
		}
		std::cout << "Descriptors OK" << std::endl;

		std::cout << "Initializing Pipeline..." << std::endl;
		PipelineConfig config{};
		config.vertShaderPath = "shaders/simple.vert.spv";
		config.fragShaderPath = "shaders/simple.frag.spv";

		// 顶点布局：位置(3) + 颜色(3) + 法线(3)
		config.vertexBinding = vk::VertexInputBindingDescription(0, sizeof(Vertex), vk::VertexInputRate::eVertex);
		config.vertexAttributes = {
			vk::VertexInputAttributeDescription(0, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, position)),
			vk::VertexInputAttributeDescription(1, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color)),
			vk::VertexInputAttributeDescription(2, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, normal))
		};

		if (!pipeline_.Initialize(context_, config, descriptors_.GetSetLayoutRaw())) {
			std::cerr << "Pipeline failed" << std::endl;
			return false;
		}
		std::cout << "Pipeline OK" << std::endl;

		// 生成网格
		std::cout << "Generating meshes..." << std::endl;
		sphereMesh_.GenerateSphere(1.0f, 20, 20,Vec3(0.8f,0.2f,0.2f));
		planeMesh_.GeneratePlane(Vec3(0, 1, 0), 10.0f, Vec3(0.2f, 0.8f, 0.2f));
		std::cout << "Meshes OK" << std::endl;

		std::cout << "Creating buffers..." << std::endl;
		if (!CreateBuffer(sphereMesh_, sphereVertexBuffer_, sphereIndexBuffer_)) {
			std::cerr << "Failed to create sphere buffers!" << std::endl;
			return false;
		}
		if (!CreateBuffer(planeMesh_, planeVertexBuffer_, planeIndexBuffer_)) {
			std::cerr << "Failed to create plane buffers!" << std::endl;
			return false;
		}
		std::cout << "Buffers OK" << std::endl;

		std::cout << "Renderer initialized successfully!" << std::endl;
		return true;
	}
	void Renderer::Shutdown() {
		vertexBuffer_.Shutdown();
		indexBuffer_.Shutdown();
		pipeline_.Shutdown();
		context_.shutdown();
	}
	void Renderer::BeginFrame()
	{
		context_.beginFrame();
		// TODO:绑定管线，设置视口等
		auto cmd = context_.getCurrentCommandBuffer();
		pipeline_.Bind(cmd);
		pipeline_.SetViewport(cmd, context_.getSwapchainExtent());
		pipeline_.SetScissor(cmd, context_.getSwapchainExtent());
	}
	void Renderer::RenderBody(const RigidBody& body,uint32_t index)
	{
		auto cmd = context_.getCurrentCommandBuffer();
		
		// 更新MVP矩阵
		UpdateMVP(index, body);
		descriptors_.Bind(cmd, pipeline_.GetLayout(), index);
		std::cout << "  Descriptors bound for index " << index << std::endl;

		//根据形状选择对应的网格和缓冲
		const Mesh* mesh = nullptr;
		VulkanBuffer* vertexBuffer = nullptr;
		VulkanBuffer* indexBuffer = nullptr;
		uint32_t indexCount = 0;

		switch(body.shapeType) {
			case ShapeType::Sphere:
				mesh = &sphereMesh_;
				vertexBuffer = &sphereVertexBuffer_;
				indexBuffer = &sphereIndexBuffer_;
				break;
			case ShapeType::Plane:
				mesh = &planeMesh_;
				vertexBuffer = &planeVertexBuffer_;
				indexBuffer = &planeIndexBuffer_;
				break;
			default:
				std::cerr << "Unsupported shape type for rendering!" << std::endl;
				return;
		}

		if(!vertexBuffer || !vertexBuffer->GetBuffer())
		{
			std::cerr << "Invalid vertex buffer for rendering!" << std::endl;
			return;
		}

		// 绑定顶点和索引缓冲
		vk::Buffer vertexBuffers[] = {vertexBuffer->GetBuffer()};
		vk::DeviceSize offsets[] = { 0 };
		cmd.bindVertexBuffers(0, 1, vertexBuffers, offsets);

		// 绘制
		if (indexBuffer->GetBuffer()) {
			//std::cout << "  Drawing indexed: " << mesh->GetIndices().size() << " indices" << std::endl;
			cmd.bindIndexBuffer(indexBuffer->GetBuffer(), 0, vk::IndexType::eUint32);
			cmd.drawIndexed(static_cast<uint32_t>(mesh->GetIndices().size()), 1, 0, 0, 0);
		}
		else {
			//std::cout << "  Drawing direct: " << mesh->GetVertices().size() << " vertices" << std::endl;
			cmd.draw(static_cast<uint32_t>(mesh->GetVertices().size()), 1, 0, 0);
		}

		std::cout << "  Draw command recorded" << std::endl;
	}
	void Renderer::RenderBodies(const std::vector<RigidBody*>& bodies)
	{
		uint32_t index = 0;
		for (const auto& body : bodies) 
		{
			if (body && index < VulkanContext::MAX_FRAMES_IN_FLIGHT) 
			{
				RenderBody(*body,index);
				index++;
			}
				
		}
	}
	void Renderer::EndFrame()
	{
		context_.endFrame();
	}
	bool Renderer::ShouldClose() const
	{
		return glfwWindowShouldClose(window_);
	}
	bool Renderer::CreateGraphicsPipeline()
	{
		return false;
	}
	bool Renderer::CreateBuffer(const Mesh& mesh, VulkanBuffer& vertexBuf, VulkanBuffer& indexBuf) {
		std::cout << "CreateBuffer: " << mesh.GetVertices().size() << " vertices, "
			<< mesh.GetIndices().size() << " indices" << std::endl;

		if (mesh.GetVertices().empty()) {
			std::cerr << "ERROR: Mesh has no vertices!" << std::endl;
			return false;
		}

		// 顶点缓冲
		vk::DeviceSize vertexSize = sizeof(Vertex) * mesh.GetVertices().size();
		std::cout << "  Vertex buffer size: " << vertexSize << std::endl;

		std::cout << "  Initializing vertex buffer..." << std::endl;
		if (!vertexBuf.Initialize(context_, vertexSize, BufferUsage::Vertex)) {
			std::cerr << "  ERROR: Vertex buffer Initialize failed!" << std::endl;
			return false;
		}
		std::cout << "  Vertex buffer initialized OK" << std::endl;

		std::cout << "  Uploading vertex data..." << std::endl;
		try {
			vertexBuf.UploadData(context_, mesh.GetVertices().data(), static_cast<size_t>(vertexSize));
		}
		catch (const std::exception& e) {
			std::cerr << "  ERROR: Vertex upload failed: " << e.what() << std::endl;
			return false;
		}
		std::cout << "  Vertex data uploaded OK" << std::endl;

		// 索引缓冲
		if (!mesh.GetIndices().empty()) {
			vk::DeviceSize indexSize = sizeof(uint32_t) * mesh.GetIndices().size();
			std::cout << "  Index buffer size: " << indexSize << std::endl;

			std::cout << "  Initializing index buffer..." << std::endl;
			if (!indexBuf.Initialize(context_, indexSize, BufferUsage::Index)) {
				std::cerr << "  ERROR: Index buffer Initialize failed!" << std::endl;
				return false;
			}
			std::cout << "  Index buffer initialized OK" << std::endl;

			std::cout << "  Uploading index data..." << std::endl;
			try {
				indexBuf.UploadData(context_, mesh.GetIndices().data(), static_cast<size_t>(indexSize));
			}
			catch (const std::exception& e) {
				std::cerr << "  ERROR: Index upload failed: " << e.what() << std::endl;
				return false;
			}
			std::cout << "  Index data uploaded OK" << std::endl;
		}

		std::cout << "  CreateBuffer SUCCESS" << std::endl;
		return true;
	}
	bool Renderer::CreateBuffers() {
		// 顶点缓冲 - 使用新的 BufferUsage 枚举
		vk::DeviceSize vertexSize = sizeof(mesh_.GetVertices()[0]) * mesh_.GetVertices().size();
		if (!vertexBuffer_.Initialize(context_, vertexSize, BufferUsage::Vertex)) {
			return false;
		}
		vertexBuffer_.UploadData(context_, mesh_.GetVertices().data(), static_cast<size_t>(vertexSize));

		// 索引缓冲
		if (!mesh_.GetIndices().empty()) {
			vk::DeviceSize indexSize = sizeof(mesh_.GetIndices()[0]) * mesh_.GetIndices().size();
			if (!indexBuffer_.Initialize(context_, indexSize, BufferUsage::Index)) {
				return false;
			}
			indexBuffer_.UploadData(context_, mesh_.GetIndices().data(), static_cast<size_t>(indexSize));
		}

		return true;
	}
	void Renderer::UpdateMVP(uint32_t index, const RigidBody& body)
	{
		UniformBufferObject ubo{};
		// Model
		ubo.model = TransformToMat4(body.transform.position,body.transform.rotation,Vec3::Ones());
		// View
		Vec3 eye(0.0f, 5.0f, 10.0f);
		Vec3 center = Vec3::Zero();
		Vec3 up(0.0f, 1.0f, 0.0f);
		ubo.view = lookAtMatrix(eye, center, up);
		// Projection
		Real aspect = static_cast<Real>(context_.getSwapchainExtent().width) / static_cast<Real>(context_.getSwapchainExtent().height);
		ubo.proj = perspectiveVulkan(fov_ * (3.14159265f / 180.0f), aspect, near_, far_);
		ubo.proj(1, 1) *= -1; // Vulkan NDC Y轴反转

		// 打印矩阵（调试用）
		std::cout << "  MVP for body at " << body.transform.position.transpose() << std::endl;
		std::cout << "    Model(3,3)=" << ubo.model(3, 3) << " translation=" << ubo.model.block<3, 1>(0, 3).transpose() << std::endl;
		std::cout << "    View translation=" << ubo.view.block<3, 1>(0, 3).transpose() << std::endl;

		descriptors_.UpdateUniformBuffer(index, ubo);
	}
}