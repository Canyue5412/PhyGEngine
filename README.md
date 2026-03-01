# PhyGEngine

项目结构

Vulkan + Eigen



项目文件结构

PhyGEngine/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                    # 入口：初始化 + 主循环
│   ├── core/                       # 基础设施层
│   │   ├── Types.h                 # Eigen类型别名、内存对齐
│   │   ├── Timer.h                 # 帧计时、DeltaTime
│   │   └── Logger.h                # 简单日志（可选）
│   ├── math/                       # 数学工具（Eigen封装）
│   │   ├── MathUtils.h             # 常用函数（Clamp、Lerp等）
│   │   └── Transform.h             # 位置+旋转封装
│   ├── physics/                    # 物理核心（纯Eigen，无Vulkan）
│   │   ├── RigidBody.h/.cpp        # 刚体组件（质量、速度、力）
│   │   ├── Collider.h              # 碰撞体基类
│   │   ├── SphereCollider.h/.cpp   # 球体碰撞
│   │   ├── AABB.h                  # 包围盒（Broad Phase）
│   │   ├── Contact.h               # 接触点数据结构
│   │   ├── CollisionDetection.h/.cpp # 碰撞检测系统
│   │   ├── Integrator.h/.cpp       # 数值积分器
│   │   ├── Constraint.h            # 约束基类（预留）
│   │   └── PhysicsWorld.h/.cpp     # 物理场景管理
│   ├── render/                     # 渲染层（Vulkan）
│   │   ├── VulkanContext.h/.cpp    # Instance/Device/Swapchain
│   │   ├── VulkanBuffer.h/.cpp     # Buffer/内存管理
│   │   ├── VulkanPipeline.h/.cpp   # 图形管线
│   │   ├── VulkanDescriptors.h/.cpp # 描述符集
│   │   ├── Mesh.h/.cpp             # 几何体数据（球、立方体）
│   │   ├── Shader.h/.cpp           # 着色器加载
│   │   ├── Camera.h/.cpp           # 观察相机
│   │   └── Renderer.h/.cpp         # 高层渲染接口
│   └── scene/                      # 场景管理（ECS或简单实体）
│       ├── Entity.h                # 游戏实体ID
│       └── Scene.h/.cpp            # 场景管理（关联物理+渲染）
├── shaders/                        # GLSL着色器
│   ├── simple.vert
│   └── simple.frag
└── assets/                         # 模型、纹理（MVP可空）
