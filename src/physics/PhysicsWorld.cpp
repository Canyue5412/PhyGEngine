#include "PhysicsWorld.hpp"
#include "RigidBody.hpp"
#include <algorithm>
#include <cmath>

namespace phy {

    void PhysicsWorld::AddBody(RigidBody* body) {
        if (body && std::find(bodies.begin(), bodies.end(), body) == bodies.end()) {
            bodies.push_back(body);
            body->UpdateInertiaWorld();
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
                body->ApplyForce(gravity * body->GetMass());
            }
        }
    }

    void PhysicsWorld::Integrate(Real dt) {
        for (auto* body : bodies) {
            Integrator::Integrate(*body, dt);
        }
    }

    void PhysicsWorld::DetectCollisions() {
        collisionDetector.DetectCollisions(bodies, contacts);
    }

    namespace {
        bool IsDynamic(const RigidBody& body) {
            return body.invMass > Real(0) && !body.isKinematic;
        }

        Real InverseEffectiveMass(const Contact& c, const Vec3& axis) {
            Real invMass = Real(0);
            if (IsDynamic(*c.bodyA)) {
                const Vec3 ra = c.rA.cross(axis);
                invMass += c.bodyA->invMass + ra.dot(c.bodyA->invInertiaWorld * ra);
            }
            if (IsDynamic(*c.bodyB)) {
                const Vec3 rb = c.rB.cross(axis);
                invMass += c.bodyB->invMass + rb.dot(c.bodyB->invInertiaWorld * rb);
            }
            return invMass;
        }

        void ApplyContactImpulse(const Contact& c, const Vec3& impulse) {
            c.bodyA->ApplyImpulse(-impulse);
            c.bodyA->ApplyAngularImpulse(c.rA.cross(-impulse));
            c.bodyB->ApplyImpulse(impulse);
            c.bodyB->ApplyAngularImpulse(c.rB.cross(impulse));
        }
    }

    void PhysicsWorld::ResolveCollisions() {
        if (contacts.empty()) return;
        std::vector<Real> bias(contacts.size());
        std::vector<Real> accNormal(contacts.size(), Real(0));
        std::vector<Vec3> accTangent(contacts.size(), Vec3::Zero());

        // 在施加任何冲量前记录碰撞前的法向速度。
        for (size_t i = 0; i < contacts.size(); ++i) {
            auto& c = contacts[i];
            auto* a = c.bodyA;
            auto* b = c.bodyB;
            const Vec3 cp = Real(0.5) * (c.pointA + c.pointB);
            c.rA = cp - a->transform.position;
            c.rB = cp - b->transform.position;
            const Real invMassN = InverseEffectiveMass(c, c.normal);
            c.massNormal = invMassN > Real(1e-8) ? Real(1) / invMassN : Real(0);
            const Vec3 rv0 = b->GetVelocityAtPoint(cp) - a->GetVelocityAtPoint(cp);
            const Real vn0 = rv0.dot(c.normal);
            const Real e = std::clamp(std::min(a->restitution, b->restitution), Real(0), Real(1));
            bias[i] = vn0 < Real(-0.2) ? -e * vn0 : Real(0);
        }

        for (int iter = 0; iter < velocityIterations; ++iter) {
            for (size_t i = 0; i < contacts.size(); ++i) {
                const auto& c = contacts[i];
                if (c.massNormal <= 0) continue;
                auto* a = c.bodyA;
                auto* b = c.bodyB;
                const Vec3& n = c.normal;
                const Vec3 cp = Real(0.5) * (c.pointA + c.pointB);
                Vec3 rv = b->GetVelocityAtPoint(cp) - a->GetVelocityAtPoint(cp);
                const Real dLambda = (bias[i] - rv.dot(n)) * c.massNormal;
                const Real old = accNormal[i];
                accNormal[i] = std::max(old + dLambda, Real(0));
                ApplyContactImpulse(c, (accNormal[i] - old) * n);

                rv = b->GetVelocityAtPoint(cp) - a->GetVelocityAtPoint(cp);
                Vec3 tangent = rv - rv.dot(n) * n;
                if (tangent.squaredNorm() <= Real(1e-12)) continue;
                tangent.normalize();
                const Real invMassT = InverseEffectiveMass(c, tangent);
                if (invMassT <= Real(1e-8)) continue;
                const Real jt = -rv.dot(tangent) / invMassT;
                const Real mu = std::sqrt(std::max(Real(0), a->friction * b->friction));
                const Real maxF = accNormal[i] * mu;
                Vec3 newAccT = accTangent[i] + jt * tangent;
                const Real lenSq = newAccT.squaredNorm();
                if (lenSq > maxF * maxF && lenSq > Real(1e-12)) {
                    newAccT *= (maxF / std::sqrt(lenSq));
                }
                ApplyContactImpulse(c, newAccT - accTangent[i]);
                accTangent[i] = newAccT;
            }
        }
    }

    void PhysicsWorld::PositionCorrection() {
        const Real percent = 0.4f;
        const Real slop = 0.01f;

        for (auto& contact : contacts) {
            if (contact.penetration <= slop) continue;

            RigidBody* a = contact.bodyA;
            RigidBody* b = contact.bodyB;

            const Real invMassA = IsDynamic(*a) ? a->invMass : Real(0);
            const Real invMassB = IsDynamic(*b) ? b->invMass : Real(0);
            const Real invMassSum = invMassA + invMassB;
            if (invMassSum <= Real(0)) continue;

            Vec3 correction = ((contact.penetration - slop) / invMassSum) * percent * contact.normal;

            a->transform.position -= correction * invMassA;
            b->transform.position += correction * invMassB;
        }
    }

} // namespace phy