//碰撞体基类
#pragma once
#include "core/Types.hpp"
#include "math/Transform.hpp"

namespace phy {

    enum class ColliderType {
        Sphere,
        Box,
        Capsule,
		Plane,
        // 后续扩展
    };

    class Collider {
    public:
        virtual ~Collider() = default;
        virtual ColliderType GetType() const = 0;

        // 局部偏移（相对于刚体中心）
        Transform localTransform;

        // 计算AABB（Broad Phase用）
        virtual void CalculateAABB(const Transform& bodyTransform, Vec3& outMin, Vec3& outMax) const = 0;
    };

    // 球体碰撞
    class SphereCollider : public Collider {
    public:
        Real radius = 1.0f;

        ColliderType GetType() const override { return ColliderType::Sphere; }

        void CalculateAABB(const Transform& bodyTransform, Vec3& outMin, Vec3& outMax) const override {
            Vec3 center = bodyTransform.ToWorld(localTransform.position);
            Vec3 extent(radius, radius, radius);
            outMin = center - extent;
            outMax = center + extent;
        }
    };
	// 平面碰撞
    class PlaneCollider : public Collider {
    public:
        Vec3 normal = Vec3(0, 1, 0);  // 平面法线
        float distance = 0;           // 平面到原点的距离

        ColliderType GetType() const override { return ColliderType::Plane; }

        void CalculateAABB(const Transform& bodyTransform, Vec3& outMin, Vec3& outMax) const override {
            // 平面无限大，返回一个很大的包围盒
            outMin = Vec3(-1e6f, -1e6f, -1e6f);
            outMax = Vec3(1e6f, 1e6f, 1e6f);
        }
    };

} // namespace phy