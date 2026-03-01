#include "PhysicsWorld.hpp"
#include "RigidBody.hpp"
#include <algorithm>
#include <iostream>

namespace phy {

    void PhysicsWorld::AddBody(RigidBody* body) {
        if (body && std::find(bodies.begin(), bodies.end(), body) == bodies.end()) {
            bodies.push_back(body);
        }
    }

    void PhysicsWorld::RemoveBody(RigidBody* body) {
        auto it = std::find(bodies.begin(), bodies.end(), body);
        if (it != bodies.end()) {
            bodies.erase(it);
        }
    }

    void PhysicsWorld::Step(Real dt) {
        ApplyGravity();
        Integrate(dt);
        DetectCollisions();
        ResolveCollisions();
        PositionCorrection();
    }

    void PhysicsWorld::ApplyGravity() {
        for (auto* body : bodies) {
            if (body->useGravity && body->invMass > 0 && !body->isKinematic) {
                body->ApplyForce(gravity / body->invMass);
            }
        }
    }

    void PhysicsWorld::Integrate(Real dt) {
        for (auto* body : bodies) {
            Integrator::Integrate(*body, dt);
        }
    }

    void PhysicsWorld::DetectCollisions() {
        contacts.clear();

        std::vector<std::pair<RigidBody*, RigidBody*>> pairs;
        collisionDetector.BroadPhase(bodies, pairs);

        for (auto& [a, b] : pairs) {
            SphereCollider colliderA, colliderB;
            colliderA.radius = 1.0f;
            colliderB.radius = 1.0f;

            Contact contact;
            if (collisionDetector.DetectCollision(a, &colliderA, b, &colliderB, contact)) {
                contacts.push_back(contact);
            }
        }
    }

    void PhysicsWorld::ResolveCollisions() 
    {
        contacts.clear();

        // 使用新的碰撞检测
        collisionDetector.DetectCollisions(bodies, contacts);

        // 日志
        if (!contacts.empty()) {
            std::cout << "Detected " << contacts.size() << " contacts" << std::endl;
            for (auto& c : contacts) {
                std::cout << "  Contact: penetration=" << c.penetration
                    << " normal=" << c.normal.transpose() << std::endl;
            }
        }
    }

    void PhysicsWorld::PositionCorrection() {
        const Real percent = 0.4f;
        const Real slop = 0.01f;

        for (auto& contact : contacts) {
            if (contact.penetration < slop) continue;

            RigidBody* a = contact.bodyA;
            RigidBody* b = contact.bodyB;

            Real invMassSum = a->invMass + b->invMass;
            if (invMassSum == 0) continue;

            Vec3 correction = (contact.penetration / invMassSum) * percent * contact.normal;

            a->transform.position += correction * a->invMass;
            b->transform.position -= correction * b->invMass;
        }
    }

} // namespace phy