#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>
#include "physics/PhysicsWorld.hpp"
#include "render/Mesh.hpp"

namespace {
    using namespace phy;
    constexpr Real dt = Real(1) / 60;

    void TestFreeFallKinematics() {
        PhysicsWorld world;
        RigidBody sphere;
        sphere.invMass = 0.5f;
        sphere.transform.position.y() = 10;
        world.AddBody(&sphere);
        for (int i = 0; i < 60; ++i) world.Step(dt);

        const Real g = world.gravity.y();
        // Exact discrete analytical solution for 60 steps of semi-implicit Euler.
        const Real expectedY = Real(10) + g * Real(0.5) * (Real(1) + dt);
        assert(std::abs(sphere.transform.position.y() - expectedY) < 1e-4f);
        assert(std::abs(sphere.linearVelocity.y() - g) < 1e-4f);
    }

    void TestSpherePlaneBounceBothOrders() {
        auto simulate = [](bool groundFirst) {
            PhysicsWorld world;
            RigidBody ground, sphere;
            ground.shapeType = ShapeType::Plane;
            ground.invMass = 0;
            ground.invInertiaLocal.setZero();
            sphere.radius = 1;
            sphere.transform.position.y() = 5;
            ground.restitution = sphere.restitution = 0.5f;
            world.AddBody(groundFirst ? &ground : &sphere);
            world.AddBody(groundFirst ? &sphere : &ground);

            std::vector<Vec2> trajectory;
            bool bounced = false;
            for (int i = 0; i < 300; ++i) {
                const Real before = sphere.linearVelocity.y();
                world.Step(dt);
                const Real vy = sphere.linearVelocity.y();
                if (before < 0 && vy > 0) bounced = true;
                trajectory.emplace_back(sphere.transform.position.y(), vy);
            }
            assert(bounced);
            assert(std::abs(sphere.transform.position.y() - 1) < 0.05f);
            assert(std::abs(sphere.linearVelocity.y()) < 0.2f);
            return trajectory;
        };
        const auto groundFirst = simulate(true);
        const auto sphereFirst = simulate(false);
        for (size_t i = 0; i < groundFirst.size(); ++i)
            assert((groundFirst[i] - sphereFirst[i]).norm() < 1e-5f);
    }

    void TestSphereVsSphereCollision() {
        PhysicsWorld world;
        world.gravity.setZero();
        RigidBody a, b;
        a.radius = b.radius = 1;
        a.restitution = b.restitution = 1;
        a.transform.position.x() = -1.5f;
        b.transform.position.x() = 1.5f;
        a.linearVelocity.x() = 2;
        b.linearVelocity.x() = -2;
        world.AddBody(&a);
        world.AddBody(&b);
        for (int i = 0; i < 60; ++i) {
            world.Step(dt);
            assert((b.transform.position - a.transform.position).norm() >= 1.9f);
        }
        assert(a.linearVelocity.x() < -1.5f);
        assert(b.linearVelocity.x() > 1.5f);
    }

    void TestQuaternionIntegration() {
        RigidBody body;
        constexpr Real pi = 3.14159f;
        body.angularVelocity = Vec3(0, pi, 0);
        for (int i = 0; i < 60; ++i) Integrator::Integrate(body, dt);
        const auto& q = body.transform.rotation;
        assert(std::abs(q.norm() - 1) < 1e-5f);
        assert(std::abs(2 * std::acos(std::abs(q.w())) - pi) < 1e-3f);
    }

    void TestOffCenterStaticAndKinematicPlane() {
        PhysicsWorld world;
        RigidBody ground, sphere;
        ground.shapeType = ShapeType::Plane;
        ground.invMass = 0;
        ground.isKinematic = true;
        // Deliberately leave ground.invInertiaLocal as default Identity to verify
        // static/kinematic bodies do not inject rotational inertia into effective mass.
        sphere.radius = 1;
        sphere.transform.position = Vec3(5, 5, 0);
        ground.restitution = sphere.restitution = 0.5f;
        world.AddBody(&ground);
        world.AddBody(&sphere);

        bool bounced = false;
        for (int i = 0; i < 300; ++i) {
            const Real before = sphere.linearVelocity.y();
            world.Step(dt);
            if (before < 0 && sphere.linearVelocity.y() > 0) bounced = true;
            assert(ground.transform.position.isZero(1e-6f));
        }
        assert(bounced);
        assert(std::abs(sphere.transform.position.y() - 1) < 0.05f);
        assert(std::abs(sphere.linearVelocity.y()) < 0.2f);
    }

    void TestFrictionAndDegenerateCases() {
        // Tangential friction decelerates horizontal sliding over a static plane.
        {
            PhysicsWorld world;
            RigidBody ground, sphere;
            ground.shapeType = ShapeType::Plane;
            ground.invMass = 0;
            ground.friction = 0.6f;
            sphere.radius = 1;
            sphere.friction = 0.6f;
            sphere.restitution = 0;
            sphere.transform.position = Vec3(0, 1.0f, 0);
            sphere.linearVelocity = Vec3(4.0f, 0, 0);
            world.AddBody(&ground);
            world.AddBody(&sphere);

            for (int i = 0; i < 120; ++i) world.Step(dt);
            assert(sphere.linearVelocity.x() < 3.5f);
            assert(std::isfinite(sphere.transform.position.x()));
        }

        // Degenerate cases: coincident spheres, zero plane normal, dual static bodies.
        {
            PhysicsWorld world;
            RigidBody s1, s2, badPlane;
            s1.radius = s2.radius = 1;
            s1.invMass = 0;
            s2.invMass = 0;
            badPlane.shapeType = ShapeType::Plane;
            badPlane.invMass = 0;
            badPlane.planeNormal = Vec3::Zero();
            world.AddBody(&s1);
            world.AddBody(&s2);
            world.AddBody(&badPlane);

            world.Step(dt);
            assert(s1.transform.position.allFinite());
            assert(s2.transform.position.allFinite());
        }
    }

    void TestMeshGeneration() {
        auto check = [](const render::Mesh& mesh) {
            assert(!mesh.GetVertices().empty());
            assert(!mesh.GetIndices().empty());
            for (const auto& vertex : mesh.GetVertices())
                assert(std::abs(vertex.normal.norm() - 1) < 1e-5f);
        };
        render::Mesh sphere, plane;
        sphere.GenerateSphere(2, 12, 24, Vec3::Ones());
        plane.GeneratePlane(Vec3::UnitY(), 10, Vec3::Ones());
        check(sphere);
        check(plane);
    }
}

int main() {
    TestFreeFallKinematics();
    TestSpherePlaneBounceBothOrders();
    TestSphereVsSphereCollision();
    TestOffCenterStaticAndKinematicPlane();
    TestFrictionAndDegenerateCases();
    TestQuaternionIntegration();
    TestMeshGeneration();
    std::cout << "All seven physics and mesh tests passed.\n";
    return 0;
}
