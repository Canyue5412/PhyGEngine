// Eigen类型别名、内存对齐及工具函数
#pragma once

#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <vector>
#include <cmath>
#include <cassert>

namespace phy
{
    // 1. 精度控制点 (统一修改此处即可切换 float/double)
    using Real = float;

    // 2. Eigen 类型别名 (基于 Real)
    using Vec2 = Eigen::Matrix<Real, 2, 1>;
    using Vec3 = Eigen::Matrix<Real, 3, 1>;
    using Vec4 = Eigen::Matrix<Real, 4, 1>;
    using Mat3 = Eigen::Matrix<Real, 3, 3>;
    using Mat4 = Eigen::Matrix<Real, 4, 4>;
    using Quat = Eigen::Quaternion<Real>;

    // 3. 对齐容器
    // 用于存储 Vec4, Mat4, Quat 等需要 16/32 字节对齐的类型
    template<typename T>
    using AlignedVec = std::vector<T, Eigen::aligned_allocator<T>>;

    /**
     * @brief 构建视图矩阵 (View Matrix)，等效于 glm::lookAt
     *
     * @param eye 相机位置
     * @param center 观察目标点
     * @param up 世界上方向向量 (通常近似 (0,1,0))
     * @return Mat4 视图矩阵
     *
     * @note 遵循 OpenGL 右手坐标系惯例：相机看向 -Z 轴
     */
    inline Mat4 lookAtMatrix(const Vec3& eye, const Vec3& center, const Vec3& up)
    {
        // 计算前向向量 (Z 轴的反方向，因为相机看向 -Z)
        Vec3 f = (eye - center).normalized();

        // 计算右向量 (X 轴)
        Vec3 s = up.cross(f).normalized();

        // 重新计算正交的上向量 (Y 轴)
        Vec3 u = f.cross(s);

        // 构造矩阵
        Mat4 res = Mat4::Identity();

        // 填充旋转部分 (行向量作为基)
        // 注意：Eigen 默认是列主序存储，但访问 operator()(row, col) 是逻辑行列
        // 第一行: X 轴 (s)
        res(0, 0) = s.x(); res(0, 1) = s.y(); res(0, 2) = s.z(); res(0, 3) = -s.dot(eye);
        // 第二行: Y 轴 (u)
        res(1, 0) = u.x(); res(1, 1) = u.y(); res(1, 2) = u.z(); res(1, 3) = -u.dot(eye);
        // 第三行: Z 轴 (f)
        res(2, 0) = f.x(); res(2, 1) = f.y(); res(2, 2) = f.z(); res(2, 3) = -f.dot(eye);
        // 第四行: 透视/齐次坐标
        res(3, 0) = Real(0); res(3, 1) = Real(0); res(3, 2) = Real(0); res(3, 3) = Real(1);

        return res;
    }

    /**
 * @brief 构建透视投影矩阵，等效于 glm::perspective
 *
 * @param fovY 垂直视场角 (单位：弧度 radians)。如果是角度需先转弧度: deg * PI / 180.0
 * @param aspect 宽高比 (width / height)
 * @param near 近裁剪面距离 (必须 > 0)
 * @param far 远裁剪面距离 (必须 > near)
 * @return Mat4 投影矩阵
 *
 * @note 遵循 OpenGL 惯例：
 *       1. 右手坐标系，相机看向 -Z 轴。
 *       2. NDC 空间 Z 范围为 [-1, 1]。
 *       3. 矩阵为列主序，可直接用于 glUniformMatrix4fv(..., GL_FALSE, ...)。
 */
    inline Mat4 perspectiveVulkan(Real fovY, Real aspect, Real near, Real far) {
        Real tanHalfFov = std::tan(fovY / Real(2));
        Mat4 res = Mat4::Zero();

        res(0, 0) = Real(1) / (aspect * tanHalfFov);
        res(1, 1) = Real(1) / tanHalfFov;

        // Vulkan Z range [0, 1]
        res(2, 2) = far / (near - far);
        res(2, 3) = (far * near) / (near - far);

        res(3, 2) = Real(-1);

        // Y 轴翻转可以在这里做，也可以在 Shader 里做，或者像之前一样乘以 -1
        // 通常建议在这里直接生成正确的 NDC Y (向下为正)
        //res(1, 1) *= -1;

        return res;
    }

    // 从 Transform 构建 Model 矩阵
    inline Mat4 TransformToMat4(const Vec3& pos, const Quat& rot, const Vec3& scale) {
        Mat4 model = Mat4::Identity();

        // 平移
        model.block<3, 1>(0, 3) = pos;

        // 旋转（四元数转矩阵）
        model.block<3, 3>(0, 0) = rot.toRotationMatrix();

        // 缩放（对角矩阵）
        model(0, 0) *= scale.x();
        model(1, 1) *= scale.y();
        model(2, 2) *= scale.z();

        return model;
    }

} // namespace phy