#pragma once
#include <raylib.h>
#include "physics_types.h"

namespace Engine {

    struct Manifold {
        Vector3 normal = { 0, 0, 0 };       // від тіла a до тіла b
        Vector3 points[4];
        float depths[4] = {};
        int count = 0;
    };

    // Вузька фаза. Підтримуються лише сфери і коробки (сфера-сфера, сфера-коробка, коробка-коробка).
    bool CollideBodies(const RigidBody& a, const RigidBody& b, Manifold& out);

    // Перетин променя (direction нормований) з формою тіла в межах [0, maxDistance].
    bool RaycastBody(const RigidBody& body, const Ray& ray, float maxDistance, float& distance, Vector3& normal);

}
