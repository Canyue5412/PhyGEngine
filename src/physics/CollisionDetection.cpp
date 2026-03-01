#include "CollisionDetection.hpp"
#include "RigidBody.hpp"
#include <algorithm>

namespace phy {

    bool CollisionDetection::SphereVsSphere(
        const SphereCollider& a, const Transform& transA,
        const SphereCollider& b, const Transform& transB,
        Contact& outContact
    ) {
        Vec3 centerA = transA.ToWorld(a.localTransform.position);
        Vec3 centerB = transB.ToWorld(b.localTransform.position);

        Vec3 diff = centerB - centerA;
        Real distSq = diff.squaredNorm();
        Real radiusSum = a.radius + b.radius;

        if (distSq >= radiusSum * radiusSum) {
            return false;
        }

        Real dist = std::sqrt(distSq);

        outContact.normal = (dist > 0) ? (diff / dist) : Vec3(0, 1, 0);
        outContact.penetration = radiusSum - dist;
        outContact.pointA = centerA + outContact.normal * a.radius;
        outContact.pointB = centerB - outContact.normal * b.radius;

        return true;
    }

    bool CollisionDetection::SphereVsSphere(RigidBody* bodyA, const SphereCollider& sphereA, RigidBody* bodyB, const SphereCollider& sphereB, Contact& outContact)
    {
        Vec3 centerA = bodyA->transform.ToWorld(sphereA.localTransform.position);
        Vec3 centerB = bodyB->transform.ToWorld(sphereB.localTransform.position);

        Vec3 diff = centerB - centerA;
        Real distSq = diff.squaredNorm();
        Real radiusSum = sphereA.radius + sphereB.radius;

        if (distSq >= radiusSum * radiusSum) {
            return false;  // 无碰撞
        }

        Real dist = std::sqrt(distSq);

        outContact.bodyA = bodyA;
        outContact.bodyB = bodyB;
        outContact.normal = (dist > 0) ? (diff / dist) : Vec3(0, 1, 0);
        outContact.penetration = radiusSum - dist;
        outContact.pointA = centerA + outContact.normal * sphereA.radius;
        outContact.pointB = centerB - outContact.normal * sphereB.radius;

        return true;
    }

    bool CollisionDetection::SphereVsPlane(RigidBody* sphereBody, const SphereCollider& sphere, RigidBody* planeBody, const PlaneCollider& plane, Contact& outContact)
    {
        Vec3 sphereCenter = sphereBody->transform.ToWorld(sphere.localTransform.position);

        // 球心到平面的有符号距离
        Real distance = plane.normal.dot(sphereCenter) + plane.distance;

        // 球半径
        Real radius = sphere.radius;

        // 碰撞检测：距离 < 半径（球在平面下方或穿透）
        if (distance > radius) {
            return false;  // 在平面之上，无碰撞
        }

        outContact.bodyA = sphereBody;
        outContact.bodyB = planeBody;

        // 法线：从球指向平面外（即平面法线方向）
        outContact.normal = plane.normal;

        // 穿透深度
        outContact.penetration = radius - distance;

        // 接触点：球表面上离平面最近的点
        outContact.pointA = sphereCenter - plane.normal * distance;

        // 平面上对应的点
        outContact.pointB = sphereCenter - plane.normal * distance;

        return true;
    }

    void CollisionDetection::BroadPhase(
        const std::vector<RigidBody*>& bodies,
        std::vector<std::pair<RigidBody*, RigidBody*>>& outPairs
    ) {
        outPairs.clear();
        for (size_t i = 0; i < bodies.size(); ++i) {
            for (size_t j = i + 1; j < bodies.size(); ++j) {
                outPairs.emplace_back(bodies[i], bodies[j]);
            }
        }
    }

    bool CollisionDetection::DetectCollision(
        RigidBody* bodyA, Collider* colliderA,
        RigidBody* bodyB, Collider* colliderB,
        Contact& outContact
    ) {
        if (!colliderA || !colliderB) return false;

        outContact.bodyA = bodyA;
        outContact.bodyB = bodyB;

        if (colliderA->GetType() == ColliderType::Sphere &&
            colliderB->GetType() == ColliderType::Sphere) {
            return SphereVsSphere(
                static_cast<const SphereCollider&>(*colliderA), bodyA->transform,
                static_cast<const SphereCollider&>(*colliderB), bodyB->transform,
                outContact
            );
        }

        return false;
    }

    void CollisionDetection::DetectCollisions(const std::vector<RigidBody*>& bodies, std::vector<Contact>& outContacts)
    {
        outContacts.clear();

        // 暴力检测所有物体对
        for (size_t i = 0; i < bodies.size(); ++i) {
            for (size_t j = i + 1; j < bodies.size(); ++j) {
                RigidBody* bodyA = bodies[i];
                RigidBody* bodyB = bodies[j];

                if (!bodyA || !bodyB) continue;

                Contact contact;
                bool hasCollision = false;

                // 根据形状类型选择检测方法
                ShapeType typeA = bodyA->shapeType;
                ShapeType typeB = bodyB->shapeType;

                // Sphere vs Sphere
                if (typeA == ShapeType::Sphere && typeB == ShapeType::Sphere) {
                    SphereCollider sphereA = GetSphereCollider(*bodyA);
                    SphereCollider sphereB = GetSphereCollider(*bodyB);
                    hasCollision = SphereVsSphere(bodyA, sphereA, bodyB, sphereB, contact);
                }
                // Sphere vs Plane (A是球，B是平面)
                else if (typeA == ShapeType::Sphere && typeB == ShapeType::Plane) {
                    SphereCollider sphere = GetSphereCollider(*bodyA);
                    PlaneCollider plane = GetPlaneCollider(*bodyB);
                    hasCollision = SphereVsPlane(bodyA, sphere, bodyB, plane, contact);
                }
                // Plane vs Sphere (A是平面，B是球)
                else if (typeA == ShapeType::Plane && typeB == ShapeType::Sphere) {
                    SphereCollider sphere = GetSphereCollider(*bodyB);
                    PlaneCollider plane = GetPlaneCollider(*bodyA);
                    hasCollision = SphereVsPlane(bodyB, sphere, bodyA, plane, contact);
                    if (hasCollision) {
                        contact.SwapBodies();  // 确保球是 bodyA
                    }
                }
                // Plane vs Plane (忽略)
                else if (typeA == ShapeType::Plane && typeB == ShapeType::Plane) {
                    continue;
                }

                if (hasCollision) {
                    outContacts.push_back(contact);
                }
            }
        }
    }

    SphereCollider CollisionDetection::GetSphereCollider(const RigidBody& body)
    {
        // 从 halfExtents.x 获取半径，或添加 radius 字段到 RigidBody
        SphereCollider sphere;
        sphere.radius = body.radius;
        sphere.localTransform.position = Vec3::Zero();
        return sphere;
    }

    PlaneCollider CollisionDetection::GetPlaneCollider(const RigidBody& body)
    {
        PlaneCollider plane;
        plane.normal = body.planeNormal.normalized();
        plane.distance = -plane.normal.dot(body.transform.position);
        return plane;
    }

} // namespace phy