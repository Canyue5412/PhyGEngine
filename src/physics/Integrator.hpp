//数值积分器
#pragma once
#include "RigidBody.hpp"

namespace phy {

    class Integrator {
    public:
        // Semi-implicit Euler（稳定、高效、常用）
        static void Integrate(RigidBody& body, Real dt) {
            if (body.isKinematic || body.invMass == 0) return;

            // 线运动：v += a*dt, x += v*dt
            Vec3 linearAccel = body.force * body.invMass;
            body.linearVelocity += linearAccel * dt;
            body.transform.position += body.linearVelocity * dt;

            // 角运动：ω += α*dt, q += 0.5*ω*q*dt
            Vec3 angularAccel = body.invInertiaWorld * body.torque;
            body.angularVelocity += angularAccel * dt;

            // 四元数积分（避免万向节锁）
            Quat q = body.transform.rotation;
            Vec3 w = body.angularVelocity;

            // dq/dt = 0.5 * w * q
            Quat qDot(0, w.x(), w.y(), w.z());
            q.coeffs() += 0.5f * (qDot * q).coeffs() * dt;
            q.normalize();  // 防止漂移

            body.transform.rotation = q;

            // 更新世界空间惯性张量
            body.UpdateInertiaWorld();

            // 清零力（下一帧重新累积）
            body.ClearForces();
        }

        // 阻尼（空气阻力）
        static void ApplyDamping(RigidBody& body, Real linearDamping, Real angularDamping, Real dt) {
            body.linearVelocity *= (1.0f - linearDamping * dt);
            body.angularVelocity *= (1.0f - angularDamping * dt);
        }
    };

} // namespace phy