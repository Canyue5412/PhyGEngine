//碰撞检测
#pragma once
#include "Contact.hpp"
#include "Collider.hpp"
#include <vector>

namespace phy {

    class CollisionDetection {
    public:
        // 球体 vs 球体
        static bool SphereVsSphere(
            const SphereCollider& a, const Transform& transA,
            const SphereCollider& b, const Transform& transB,
            Contact& outContact
        );
        static bool SphereVsSphere(
            RigidBody* bodyA, const SphereCollider& sphereA,
            RigidBody* bodyB, const SphereCollider& sphereB,
            Contact& outContact);

		// 球体 vs 平面
        static bool SphereVsPlane(
            const SphereCollider& sphere, const Transform& transSphere,
			const RigidBody& planeBody, const Transform& transPlane,
            Contact& outContact
		);
        static bool SphereVsPlane(
            RigidBody* sphereBody, const SphereCollider& sphere,
            RigidBody* planeBody, const PlaneCollider& plane,
            Contact& outContact);

        // 暴力Broad Phase（O(n²)，MVP够用）
        void BroadPhase(
            const std::vector<RigidBody*>& bodies,
            std::vector<std::pair<RigidBody*, RigidBody*>>& outPairs
        );

        // Narrow Phase主入口
        bool DetectCollision(
            RigidBody* bodyA, Collider* colliderA,
            RigidBody* bodyB, Collider* colliderB,
            Contact& outContact
        );

        // 主入口：根据形状类型分发
        void DetectCollisions(
            const std::vector<RigidBody*>& bodies,
            std::vector<Contact>& outContacts);

        // 辅助：获取或创建临时碰撞体
        SphereCollider GetSphereCollider(const RigidBody& body);
        PlaneCollider GetPlaneCollider(const RigidBody& body);
    };

} // namespace phy