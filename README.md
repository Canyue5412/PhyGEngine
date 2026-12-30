# PhyGEngine

> A modular C++20 physics & real-time rendering engine built with **Eigen3**, **Vulkan (`vulkan.hpp`)**, and **GLFW**.
>
> 一个基于 **C++20**、**Eigen3** 与 **Vulkan (`vulkan.hpp`)** 构建的模块化物理与实时渲染引擎。

[![Language](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/20)
[![Build](https://img.shields.io/badge/CMake-3.12%2B-064F8C.svg)](https://cmake.org/)
[![Graphics](https://img.shields.io/badge/Vulkan-1.2%2B-AC162C.svg)](https://www.vulkan.org/)
[![Math](https://img.shields.io/badge/Math-Eigen3-4C9AFF.svg)](https://eigen.tuxfamily.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

[中文文档](#中文文档) | [English Documentation](#english-documentation)

---

## 中文文档

### 项目定位

`PhyGEngine` 是一个以工程清晰度与可验证性为导向的 C++20 物理仿真与 Vulkan 渲染引擎项目。项目采用**物理与渲染解耦**的架构设计：

- **`PhyGPhysics`（纯 Eigen3 静态库）**：不依赖任何图形 API 或窗口库，可独立构建并在无 GPU / 无 Vulkan SDK 环境下运行物理仿真与 CTest 单元测试。
- **`PhyGEngine`（Vulkan + GLFW 渲染应用）**：基于 `vulkan.hpp` 动态分发器、GLSL → SPIR-V 着色器自动编译管线与程序化几何网格，将物理世界中的刚体状态实时渲染到窗口。

### 系统架构

```mermaid
flowchart TB
    Main["main.cpp (Main Loop & Fixed/Clamped dt)"]

    subgraph Physics["PhyGPhysics (Eigen3 Only, Zero Graphics Dependency)"]
        direction TB
        PW["PhysicsWorld::Step(dt)"]
        G["ApplyGravity"]
        INT["Integrator (Semi-implicit Euler + Quaternion)"]
        CD["CollisionDetection (Sphere-Sphere / Sphere-Plane, Normal A->B)"]
        SI["Sequential Impulse Solver (Restitution + Coulomb Friction)"]
        PC["PositionCorrection (Slop-aware Linear Projection)"]
        PW --> G --> INT --> CD --> SI --> PC
    end

    subgraph Render["Vulkan Renderer (vulkan.hpp + GLFW)"]
        direction TB
        R["Renderer"]
        VC["VulkanContext (Instance / Device / Swapchain / Sync)"]
        VP["VulkanPipeline (SPIR-V Shaders & Pipeline Layout)"]
        VD["VulkanDescriptors (Uniform Buffer / MVP)"]
        VB["VulkanBuffer (Staging -> DeviceLocal Vertex/Index)"]
        M["Mesh (Procedural Sphere / Plane)"]
        R --> VC
        R --> VP
        R --> VD
        R --> VB
        M --> VB
    end

    Shaders["shaders/*.vert, *.frag --(glslc)--> *.spv"]

    Main -->|"world.Step(dt)"| PW
    PW -->|"RigidBody Transforms"| R
    Shaders --> VP
    Main -->|"BeginFrame / RenderBodies / EndFrame"| R
```

### 当前已实现功能

- **刚体与数学基础（`src/core/`, `src/math/`, `src/physics/`）**
  - 基于 `Eigen3` 的可切换精度别名（`Real`, `Vec2/3/4`, `Mat3/4`, `Quat`）与 Vulkan 视图/透视投影矩阵工具。
  - `RigidBody` 支持质量倒数、局部/世界空间惯性张量同步、外力/力矩/冲量/角冲量施加与接触点速度计算。
  - `Integrator` 实现半隐式欧拉线速度/位置积分与单位四元数角速度积分。
- **碰撞检测与顺序冲量求解（`CollisionDetection`, `PhysicsWorld`）**
  - 统一 `Contact.normal` 为从 `bodyA` 指向 `bodyB` 的单位法线，支持 **Sphere vs Sphere** 与 **Sphere vs Plane**（与刚体注册顺序无关）。
  - 顺序冲量求解器（Sequential Impulse）支持非负法向累积冲量、恢复系数（含低速防抖阈值）与库仑切向摩擦，并配合带 `slop` 阈值的线性位置修正防止穿透。
- **Vulkan 渲染与着色器管线（`src/render/`, `shaders/`）**
  - `VulkanContext` 管理 Instance、Surface、物理/逻辑设备、Swapchain、RenderPass、Framebuffer、CommandPool 及双帧同步对象。
  - `VulkanBuffer` 封装 HostVisible 缓冲与 Staging Buffer 到 DeviceLocal 显存传输。
  - CMake 集成 `glslc` 自动编译 GLSL 着色器至 SPIR-V，并在构建后部署至可执行文件目录。
  - 内置自由落体球体与静态地面的实时物理渲染示例（`src/main.cpp`）。
- **自动化物理单元测试（`tests/PhysicsTests.cpp`）**
  - 覆盖自由落体运动学、球体-平面双添加顺序反弹与收敛、非原点静态/运动学平面碰撞、球体-球体弹性迎面碰撞、切向摩擦与退化边界、四元数积分归一化及程序化网格生成（7 项测试通过 CTest 运行）。

### 目录结构

```text
PhyGEngine/
├── CMakeLists.txt                  # 顶层 CMake（拆分 PhyGPhysics / PhyGEngine / PhyGPhysicsTests）
├── CMakeSettings.json              # Visual Studio / WSL CMake 配置
├── LICENSE                         # MIT 许可证
├── shaders/
│   ├── CMakeLists.txt              # glslc 自动编译 GLSL -> SPIR-V
│   ├── simple.vert                 # 顶点着色器（MVP 变换）
│   └── simple.frag                 # 片元着色器
├── src/
│   ├── main.cpp                    # 入口：GLFW + Vulkan 初始化与球体下落演示主循环
│   ├── PhyGEngine.hpp              # 聚合头文件
│   ├── core/                       # Types.hpp, Timer.hpp, Logger.hpp
│   ├── math/                       # Transform.hpp, MathUtils.hpp
│   ├── physics/                    # RigidBody, Collider, Contact, Integrator, CollisionDetection, PhysicsWorld
│   ├── render/                     # VulkanContext, VulkanBuffer, VulkanDescriptors, VulkanPipeline, Mesh, Render
│   └── scene/                      # Entity.hpp, Scene.hpp/.cpp（场景层预留）
└── tests/
    └── PhysicsTests.cpp            # 纯 Eigen 物理核心与网格单元测试
```

### 依赖项

| 依赖 | 用途 | 必需范围 |
|---|---|---|
| CMake >= 3.12 & C++20 编译器 (MSVC / GCC / Clang) | 构建系统 | 全部目标 |
| [Eigen3](https://eigen.tuxfamily.org/) | 线性代数与物理求解 | 全部目标 |
| [Vulkan SDK](https://vulkan.lunarg.com/)（含 `glslc`） | Vulkan 渲染与 SPIR-V 编译 | 仅 `PHY_BUILD_APP=ON` |
| [GLFW 3](https://www.glfw.org/) | 窗口与 Vulkan Surface | 仅 `PHY_BUILD_APP=ON` |

### 构建与测试指南

#### 1. 仅构建物理核心与运行单元测试（无需 Vulkan SDK / GLFW）

```bash
# Windows (MSVC + Ninja，通过 CMAKE_PREFIX_PATH 指定 Eigen3 或使用 vcpkg toolchain)
cmake -S . -B build_tests -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPHY_BUILD_APP=OFF -DPHY_BUILD_TESTS=ON \
  -DCMAKE_PREFIX_PATH="<path-to-eigen3>"
cmake --build build_tests
ctest --test-dir build_tests --output-on-failure
```

```bash
# Linux / WSL (Ubuntu)
sudo apt install build-essential cmake ninja-build libeigen3-dev
cmake -S . -B build_tests -G Ninja -DPHY_BUILD_APP=OFF -DPHY_BUILD_TESTS=ON
cmake --build build_tests
ctest --test-dir build_tests --output-on-failure
```

#### 2. 构建完整 Vulkan 渲染应用 + 单元测试

确保已安装 Vulkan SDK（设置 `VULKAN_SDK` 环境变量）、Eigen3 与 GLFW3（推荐使用 `vcpkg` 或系统包管理器）：

```bash
# Windows (MSVC + Ninja + vcpkg)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="<path-to-vcpkg>/scripts/buildsystems/vcpkg.cmake"
cmake --build build
ctest --test-dir build --output-on-failure
./build/PhyGEngine.exe
```

```bash
# Linux / WSL (Ubuntu)
sudo apt install build-essential cmake ninja-build libeigen3-dev libglfw3-dev libvulkan-dev glslc
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/PhyGEngine
```

### Roadmap

- [ ] **Vulkan 渲染器增强**：补全深度缓冲附件并重新启用深度测试；将每物体 MVP 升级为动态 UBO 或 Push Constants（按 `currentFrame` 同步，解除 2 物体上限）；处理窗口缩放时的 Swapchain 重建。
- [ ] **碰撞与求解扩展**：实现 AABB Broad Phase 空间加速（替代 `O(n²)` 遍历）、补全 Box/OBB 与 Capsule 碰撞检测、接入基础关节约束（`Constraint`）。
- [ ] **场景与交互**：完善 `Camera`（自由漫游/轨道视角）与 `Scene`/ECS 实体管理，引入固定时间步长累加器（Fixed Timestep Accumulator）与基础光照着色器。

---

## English Documentation

### Overview

`PhyGEngine` is a modular C++20 physics simulation and Vulkan real-time rendering engine designed with clean separation between simulation and presentation:

- **`PhyGPhysics` (Eigen3-only static library)**: Completely decoupled from Vulkan and GLFW, enabling headless builds and fast CTest physics verification on any platform.
- **`PhyGEngine` (Vulkan + GLFW application)**: Built on `vulkan.hpp` with dynamic dispatch, automated GLSL-to-SPIR-V shader compilation via `glslc`, and procedural geometry buffers.

### Architecture

See the [Mermaid architecture diagram](#系统架构) above showing the decoupled loop between `PhyGPhysics` (gravity, semi-implicit Euler + quaternion integration, narrow-phase collision detection, sequential impulse solver, and slop-aware position correction) and the Vulkan rendering pipeline.

### Current Features

- **Core Physics (`PhyGPhysics`)**:
  - Configurable precision math types (`Eigen3`) and transform utilities.
  - Rigid body dynamics with inverse mass, world-space inertia tensor updates, forces/torques/impulses, and semi-implicit Euler + normalized quaternion integration.
  - Consistent **A → B** contact normal convention for Sphere–Sphere and Sphere–Plane collisions (order-independent).
  - Iterative Sequential Impulse solver with restitution (including low-velocity resting threshold), Coulomb friction, and slop-aware linear position correction.
- **Vulkan Rendering (`PhyGEngine`)**:
  - `vulkan.hpp` dynamic loader setup, swapchain, render pass, framebuffers, staging-to-device-local vertex/index buffers, and automated `glslc` SPIR-V compilation.
  - Interactive falling-sphere physics demo (`src/main.cpp`) with procedural sphere and plane meshes.
- **Unit Tests (`tests/PhysicsTests.cpp`)**:
  - Self-contained CTest suite (7 test cases) covering free-fall kinematics, order-independent sphere–plane bounce and resting convergence, off-center static/kinematic plane contact, elastic sphere–sphere head-on collision, tangential friction and degenerate inputs, quaternion integration stability, and procedural mesh generation.

### Build & Test

#### Physics Core + Unit Tests Only (No Vulkan SDK Required)

```bash
cmake -S . -B build_tests -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPHY_BUILD_APP=OFF -DPHY_BUILD_TESTS=ON \
  -DCMAKE_PREFIX_PATH="<path-to-eigen3>"
cmake --build build_tests
ctest --test-dir build_tests --output-on-failure
```

#### Full Application (Vulkan + GLFW + Eigen3)

```bash
# Linux (Ubuntu/Debian)
sudo apt install build-essential cmake ninja-build libeigen3-dev libglfw3-dev libvulkan-dev glslc
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/PhyGEngine
```

On Windows, configure with MSVC + Ninja and pass either `-DCMAKE_TOOLCHAIN_FILE="<vcpkg>/scripts/buildsystems/vcpkg.cmake"` or `-DCMAKE_PREFIX_PATH="<Eigen3>;<GLFW>"` with `VULKAN_SDK` set.

### Roadmap

- [ ] **Vulkan Renderer**: Add a depth attachment and re-enable depth testing; migrate per-object MVP uniforms to dynamic UBOs or push constants indexed per frame-in-flight; add swapchain recreation on window resize.
- [ ] **Physics Expansion**: AABB broad-phase culling, Box/OBB & Capsule colliders, and joint constraints (`Constraint`).
- [ ] **Scene & Visuals**: Interactive `Camera`, `Scene` entity management, fixed-timestep accumulator, and Blinn-Phong / PBR shading.

---

## License

This project is licensed under the [MIT License](LICENSE).
