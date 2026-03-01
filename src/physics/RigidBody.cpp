#include "RigidBody.hpp"

namespace phy {

    void RigidBody::ApplyForce(const Vec3& f) {
        if (invMass > 0 && !isKinematic) {
            force += f;
        }
    }

    void RigidBody::ApplyTorque(const Vec3& t) {
        if (invMass > 0 && !isKinematic) {
            torque += t;
        }
    }

    void RigidBody::ApplyForceAtPoint(const Vec3& f, const Vec3& worldPoint) {
        if (invMass > 0 && !isKinematic) {
            force += f;
            torque += (worldPoint - transform.position).cross(f);
        }
    }

    void RigidBody::ApplyImpulse(const Vec3& impulse) {
        if (invMass > 0 && !isKinematic) {
            linearVelocity += impulse * invMass;
        }
    }

    void RigidBody::ApplyAngularImpulse(const Vec3& impulse) {
        if (invMass > 0 && !isKinematic) {
            angularVelocity += invInertiaWorld * impulse;
        }
    }

    void RigidBody::UpdateInertiaWorld() {
        Mat3 R = transform.rotation.toRotationMatrix();
        invInertiaWorld = R * invInertiaLocal * R.transpose();
    }

    void RigidBody::ClearForces() {
        force.setZero();
        torque.setZero();
    }

    Vec3 RigidBody::GetVelocityAtPoint(const Vec3& worldPoint) const {
        Vec3 r = worldPoint - transform.position;
        return linearVelocity + angularVelocity.cross(r);
    }

} // namespace phy