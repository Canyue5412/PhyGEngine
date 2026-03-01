#include "PhyGEngine.hpp"

using namespace phy;

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "PhyGEngine - Physics Test", nullptr, nullptr);

    if (!window) {
        std::cerr << "Failed to create window" << std::endl;
        glfwTerminate();
        return -1;
    }

    if (!glfwVulkanSupported()) {
        std::cerr << "Vulkan not supported" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // 初始化渲染器
    render::Renderer renderer;
    if (!renderer.Initialize(window))
    {
        std::cerr << "Failed to initialize renderer" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
		return -1;
    }

	// 初始化物理世界
    PhysicsWorld world;
    world.gravity = Vec3(0, -9.8f, 0);

    std::vector<std::unique_ptr<RigidBody>> bodies;

    // 地面
    auto ground = std::make_unique<RigidBody>();
    ground->transform.position = Vec3(0, 0, 0);
    ground->invMass = 0;
    ground->isKinematic = true;
	ground->shapeType = ShapeType::Plane;
	ground->planeNormal = Vec3(0, 1, 0);
    bodies.push_back(std::move(ground));

    // 下落球体
    auto sphere = std::make_unique<RigidBody>();
    sphere->transform.position = Vec3(0, 10, 0);
    sphere->linearVelocity = Vec3(0, 0, 0);
    sphere->restitution = 0.5f;
	sphere->shapeType = ShapeType::Sphere;
    bodies.push_back(std::move(sphere));

    for (auto& body : bodies) {
        world.AddBody(body.get());
    }

	// 主循环
    Timer timer;
    int frameCount = 0;
    float logTimer = 0;

    while (!glfwWindowShouldClose(window)) {
        float dt = timer.Tick();
        dt = std::min(dt, 0.05f);

        glfwPollEvents();

        // 物理更新
        world.Step(dt);

		// 渲染
		renderer.BeginFrame();
        renderer.RenderBodies(world.GetBodies());
		renderer.EndFrame();

		glfwPollEvents();

        // 日志
        logTimer += dt;
        if (logTimer > 0.5f) {
            auto& sphereRef = *bodies[1];
            std::cout << "Pos: " << sphereRef.transform.position.transpose()
                << " Vel: " << sphereRef.linearVelocity.transpose() << std::endl;
            logTimer = 0;
        }

        frameCount++;
    }

    std::cout << "Total frames: " << frameCount << std::endl;

	renderer.Shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}