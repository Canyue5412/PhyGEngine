#pragma once
#include "core/Types.hpp"
#include <vector>

namespace phy::render {

    struct Vertex {
        Vec3 position;
        Vec3 color;
        Vec3 normal;
    };

    class Mesh {
    public:
        void GenerateSphere(float radius, uint32_t stacks, uint32_t slices, const Vec3& color);
        void GenerateTriangle(); // 临时测试
		void GenerateBox(const Vec3& halfExtents,const Vec3& color);
		void GeneratePlane(const Vec3& normal, Real size, const Vec3& color);

        const std::vector<Vertex>& GetVertices() const { return vertices_; }
        const std::vector<uint32_t>& GetIndices() const { return indices_; }

        void Clear()
        {
            vertices_.clear();
			indices_.clear();
        }

    private:
        std::vector<Vertex> vertices_;
        std::vector<uint32_t> indices_;
    };

} // namespace phy::render