#pragma once
#include <raylib.h>
#include "physics_types.h"

namespace Engine {

    struct Manifold {
        Vector3 normal = { 0, 0, 0 };
        Vector3 points[4];
        float depths[4] = {};
        int count = 0;
    };


    bool CollideBodies(const RigidBody& a, const RigidBody& b, Manifold& out);


    bool RaycastBody(const RigidBody& body, const Ray& ray, float maxDistance, float& distance, Vector3& normal);

}
