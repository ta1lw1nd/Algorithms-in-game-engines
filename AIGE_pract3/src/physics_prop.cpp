#include "physics_prop.h"
#include <cmath>
#include <raymath.h>
#include "physics_math.h"

namespace Engine {

    PhysicsProp::PhysicsProp(Model* model, Vector3 position, Quaternion rotation, const PhysicsBodyDesc& desc, Color color, bool visible)
        : model(model), color(color), visible(visible) {
        transform.position = position;
        transform.rotation = rotation;
        if (desc.shape == ShapeType::Sphere) {
            float d = desc.radius * 2.0f;
            transform.scale = { d, d, d };
        } else {
            transform.scale = { desc.halfExtents.x * 2.0f, desc.halfExtents.y * 2.0f, desc.halfExtents.z * 2.0f };
        }
        SetPhysicsDesc(desc);
    }

    BoundingBox PhysicsProp::GetBounds() const {
        const PhysicsBodyDesc& d = *physicsDesc;
        Vector3 p = transform.position;
        Vector3 e;
        if (d.shape == ShapeType::Sphere) {
            e = { d.radius, d.radius, d.radius };
        } else {
            Mat3 R = pm::MatFromQuat(transform.rotation);
            Vector3 h = d.halfExtents;
            e = { fabsf(R.m[0]) * h.x + fabsf(R.m[1]) * h.y + fabsf(R.m[2]) * h.z,
                  fabsf(R.m[3]) * h.x + fabsf(R.m[4]) * h.y + fabsf(R.m[5]) * h.z,
                  fabsf(R.m[6]) * h.x + fabsf(R.m[7]) * h.y + fabsf(R.m[8]) * h.z };
        }
        return { { p.x - e.x, p.y - e.y, p.z - e.z }, { p.x + e.x, p.y + e.y, p.z + e.z } };
    }

    void PhysicsProp::Draw() {
        if (!visible) return;
        Vector3 axis;
        float angle;
        QuaternionToAxisAngle(transform.rotation, &axis, &angle);
        if (fabsf(angle) < 1e-5f) axis = { 0.0f, 1.0f, 0.0f };
        float degrees = angle * RAD2DEG;
        DrawModelEx(*model, transform.position, axis, degrees, transform.scale, color);
        DrawModelWiresEx(*model, transform.position, axis, degrees, transform.scale, Color{ 20, 20, 30, 160 });
    }

}
