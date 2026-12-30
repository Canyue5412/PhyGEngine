#include "Mesh.hpp"
#include <cmath>
#if __has_include(<numbers>)
#include <numbers>
#endif

namespace phy::render {

    void Mesh::GenerateTriangle() {
        vertices_ = {
            {{0.0f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
            {{0.5f, 0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
            {{-0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}}
        };
        indices_ = { 0, 1, 2 };
    }

    void Mesh::GenerateBox(const Vec3& halfExtents, const Vec3& color)
    {
        Clear();

        // 8 个顶点
        Vec3 vertices[8] = {
            {-halfExtents.x(), -halfExtents.y(), -halfExtents.z()},
            { halfExtents.x(), -halfExtents.y(), -halfExtents.z()},
            { halfExtents.x(),  halfExtents.y(), -halfExtents.z()},
            {-halfExtents.x(),  halfExtents.y(), -halfExtents.z()},
            {-halfExtents.x(), -halfExtents.y(),  halfExtents.z()},
            { halfExtents.x(), -halfExtents.y(),  halfExtents.z()},
            { halfExtents.x(),  halfExtents.y(),  halfExtents.z()},
            {-halfExtents.x(),  halfExtents.y(),  halfExtents.z()},
        };

        // 6 个面，每个面 4 个顶点
        // 简化：用 12 个三角形
        // ... 实现省略，或直接用三角形列表 ...
    }

    void Mesh::GeneratePlane(const Vec3& normal, Real size, const Vec3& color)
    {
        Clear();

        // 创建垂直于 normal 的平面
        Vec3 tangent = (std::abs(normal.y()) < 0.99f) ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
        Vec3 bitangent = normal.cross(tangent).normalized();
        tangent = bitangent.cross(normal);

        float s = size;
        Vec3 center = normal * 0;  // 过原点，实际位置由 Model 矩阵控制

        vertices_ = {
            {center - tangent * s - bitangent * s, color, normal},
            {center + tangent * s - bitangent * s, color, normal},
            {center + tangent * s + bitangent * s, color, normal},
            {center - tangent * s + bitangent * s, color, normal},
        };

        indices_ = { 0, 1, 2, 0, 2, 3 };
    }

    void Mesh::GenerateSphere(float radius, uint32_t stacks, uint32_t slices,const Vec3& color) {
		Clear();

#ifdef __cpp_lib_math_constants
        constexpr float pi = std::numbers::pi_v<float>;
#else
        constexpr float pi = 3.14159265358979323846f;
#endif
        // 顶点生成
        for (uint32_t i = 0; i <= stacks; ++i) {
            float phi = pi * i / stacks;
            for (uint32_t j = 0; j <= slices; ++j) {
                float theta = 2 * pi * j / slices;

                float x = radius * std::sin(phi) * std::cos(theta);
                float y = radius * std::cos(phi);
                float z = radius * std::sin(phi) * std::sin(theta);

                Vec3 pos(x, y, z);
                Vec3 normal = pos.normalized();

                vertices_.push_back({ pos, color, normal });
            }
        }

        // 索引生成
        for (uint32_t i = 0; i < stacks; ++i) {
            for (uint32_t j = 0; j < slices; ++j) {
                uint32_t p0 = i * (slices + 1) + j;
                uint32_t p1 = p0 + slices + 1;

                indices_.push_back(p0);
                indices_.push_back(p1);
                indices_.push_back(p0 + 1);

                indices_.push_back(p0 + 1);
                indices_.push_back(p1);
                indices_.push_back(p1 + 1);
            }
        }
    }

} // namespace phy::render