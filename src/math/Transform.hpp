//位置+旋转封装
#pragma once
#include "core/Types.hpp"

namespace phy {
    class Transform {
    public:
        Vec3 position = Vec3::Zero();
        Quat rotation = Quat::Identity();

        // 局部点转世界
        Vec3 ToWorld(const Vec3& localPoint) const {
            return rotation * localPoint + position;
        }

        // 世界点转局部
        Vec3 ToLocal(const Vec3& worldPoint) const {
            return rotation.inverse() * (worldPoint - position);
        }

        // 世界向量转局部（忽略位移）
        Vec3 VectorToLocal(const Vec3& worldVec) const {
            return rotation.inverse() * worldVec;
        }

        // 获取4x4矩阵（Vulkan渲染用）
        Mat4 GetMatrix() const {
            Mat4 m = Mat4::Identity();
            m.block<3, 3>(0, 0) = rotation.toRotationMatrix();
            m.block<3, 1>(0, 3) = position;
            return m;
        }

        // 前进方向（Z轴）
        Vec3 Forward() const { return rotation * Vec3(0, 0, 1); }
        Vec3 Up() const { return rotation * Vec3(0, 1, 0); }
        Vec3 Right() const { return rotation * Vec3(1, 0, 0); }
    };
}