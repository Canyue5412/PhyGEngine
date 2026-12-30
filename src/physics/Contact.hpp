//接触点数据结构
#pragma once
#include "core/Types.hpp"

namespace phy {

    struct RigidBody;  // 前向声明

    struct Contact {
        RigidBody* bodyA = nullptr;
        RigidBody* bodyB = nullptr;

        Vec3 pointA;        // A上的接触点（世界空间）
        Vec3 pointB;        // B上的接触点（世界空间）
        Vec3 normal;        // 从A指向B的单位法线
        Real penetration = 0;  // 穿透深度（>0表示重叠）

        // 求解用数据（缓存）
        Vec3 rA = Vec3::Zero(), rB = Vec3::Zero();        // 接触点相对中心向量
        Real massNormal = 0;    // 有效质量（法线方向）

        void SwapBodies() {
            std::swap(bodyA, bodyB);
            std::swap(pointA, pointB);
            std::swap(rA, rB);
            normal = -normal;
        }
    };

} // namespace phy