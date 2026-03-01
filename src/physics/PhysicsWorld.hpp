//物理场景管理
#pragma once
#include "RigidBody.hpp"
#include "Integrator.hpp"
#include "CollisionDetection.hpp"
#include "Contact.hpp"
#include "Collider.hpp"
#include <vector>

namespace phy {

    class PhysicsWorld {
    public:
        // 全局设置
        Vec3 gravity = Vec3(0, -9.8f, 0);
        int velocityIterations = 8;      // 速度求解迭代
        int positionIterations = 3;      // 位置修正迭代（防穿透）

        void AddBody(RigidBody* body);
        void RemoveBody(RigidBody* body);

        // 单步模拟
        void Step(Real dt);

        const std::vector<RigidBody*>& GetBodies() const { return bodies; }

    private:
        std::vector<RigidBody*> bodies;
        std::vector<Contact> contacts;
        CollisionDetection collisionDetector;

        void ApplyGravity();
        void Integrate(Real dt);
        void DetectCollisions();
        void ResolveCollisions();
        void PositionCorrection();  // 防止漂移
    };

} // namespace phy