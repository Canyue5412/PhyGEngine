//刚体组件
#pragma once
#include "core/Types.hpp"
#include "math/Transform.hpp"

namespace phy {
    enum class ShapeType {
        Sphere,
        Box,
        Plane, // 无限大平面
        Capsule,
        Mesh
	};

    enum class BodyType {
        Static,
        Dynamic,
        Kinematic
	};

    struct RigidBody {
        // 质量（invMass=0表示静态/无限质量）
        Real invMass = 1.0f;
        Mat3 invInertiaLocal = Mat3::Identity();
        Mat3 invInertiaWorld = Mat3::Identity();

		ShapeType shapeType = ShapeType::Sphere;
		Real radius = 1.0f; // 仅 Sphere 使用，表示球体半径，代替halfExtents.x
        Vec3 halfExtents = Vec3(1, 1, 1);

		Vec3 planeNormal = Vec3(0, 1, 0); // 仅 Plane 使用，表示平面法线方向
		Real planeOffset = 0; // 仅 Plane 使用，表示平面到原点的距离（沿法线方向）

        // 运动学状态
        Transform transform;
        Vec3 linearVelocity = Vec3::Zero();
        Vec3 angularVelocity = Vec3::Zero();

        // 力累积（每帧清零）
        Vec3 force = Vec3::Zero();
        Vec3 torque = Vec3::Zero();

        // 材质属性
        Real restitution = 0.5f;    // 弹性 [0,1]
        Real friction = 0.3f;       // 摩擦 [0,1]

        // 状态标志
        bool isKinematic = false;   // true=不受物理模拟控制
        bool useGravity = true;     // 是否受重力影响

        // 方法声明
        void ApplyForce(const Vec3& f);
        void ApplyTorque(const Vec3& t);
        void ApplyForceAtPoint(const Vec3& f, const Vec3& worldPoint);
        void ApplyImpulse(const Vec3& impulse);
        void ApplyAngularImpulse(const Vec3& impulse);

        void UpdateInertiaWorld();
        void ClearForces();

        // 工具
        Vec3 GetVelocityAtPoint(const Vec3& worldPoint) const;
        Real GetMass() const { return invMass > 0 ? 1.0f / invMass : 0; }
    };
}