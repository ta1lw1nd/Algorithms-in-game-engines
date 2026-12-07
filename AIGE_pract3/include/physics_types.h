#pragma once
#include <cstdint>
#include <raylib.h>

namespace Engine {

    class GameObject;

    enum class ShapeType { Sphere, Box };

    // Фізичний матеріал. mass <= 0 означає статичне тіло (нескінченна маса).
    struct PhysicsMaterial {
        float mass = 1.0f;
        float restitution = 0.3f;   // коефіцієнт пружності
        float friction = 0.5f;      // коефіцієнт тертя Кулона (для тангенційних обмежень)
    };

    // Конфігурація фізичного тіла, яку надає ігровий об'єкт (GameObject::GetPhysicsDesc).
    struct PhysicsBodyDesc {
        ShapeType shape = ShapeType::Box;
        float radius = 0.5f;                            // для сфери
        Vector3 halfExtents = { 0.5f, 0.5f, 0.5f };     // для коробки (половинні розміри у локальних осях)
        PhysicsMaterial material;

        bool IsStatic() const { return material.mass <= 0.0f; }

        static PhysicsBodyDesc Sphere(float radius, float mass, float restitution = 0.3f, float friction = 0.5f) {
            PhysicsBodyDesc d;
            d.shape = ShapeType::Sphere;
            d.radius = radius;
            d.material = { mass, restitution, friction };
            return d;
        }
        static PhysicsBodyDesc Box(Vector3 halfExtents, float mass, float restitution = 0.3f, float friction = 0.5f) {
            PhysicsBodyDesc d;
            d.shape = ShapeType::Box;
            d.halfExtents = halfExtents;
            d.material = { mass, restitution, friction };
            return d;
        }
    };

    struct Mat3 {
        float m[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };     // row-major
    };

    struct RigidBody {
        uint32_t id = 0;
        GameObject* owner = nullptr;
        PhysicsBodyDesc desc;
        bool enabled = false;

        Vector3 position = { 0, 0, 0 };
        Quaternion rotation = { 0, 0, 0, 1 };
        Vector3 linearVelocity = { 0, 0, 0 };
        Vector3 angularVelocity = { 0, 0, 0 };
        Vector3 force = { 0, 0, 0 };
        Vector3 torque = { 0, 0, 0 };

        float invMass = 0.0f;
        Vector3 invInertiaLocal = { 0, 0, 0 };
        Mat3 invInertiaWorld;
        Mat3 rotationMatrix;
        BoundingBox aabb{};

        bool IsStatic() const { return invMass == 0.0f; }
    };

    enum class CollisionEventType { Begin, End };

    struct CollisionEvent {
        CollisionEventType type = CollisionEventType::Begin;
        GameObject* a = nullptr;
        GameObject* b = nullptr;
        Vector3 point = { 0, 0, 0 };
        Vector3 normal = { 0, 0, 0 };   // від a до b
        float impulse = 0.0f;           // сумарний нормальний імпульс пари за крок (для Begin)
    };

    struct RaycastHit {
        bool hit = false;
        GameObject* object = nullptr;
        Vector3 point = { 0, 0, 0 };
        Vector3 normal = { 0, 0, 0 };
        float distance = 0.0f;
    };

}
