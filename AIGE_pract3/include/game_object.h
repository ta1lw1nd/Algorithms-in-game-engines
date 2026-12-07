#pragma once
#include <optional>
#include <raylib.h>
#include "physics_types.h"
#include "spatial_hash_grid.h"

namespace Engine {

    class GameWorld;

    enum class EditorObjectType { None, Cube1, Cube10, PlayerSpawn, CameraSpawn };

    struct Transform {
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        Quaternion rotation = { 0.0f, 0.0f, 0.0f, 1.0f };
        Vector3 scale = { 1.0f, 1.0f, 1.0f };
    };

    class GameObject {
        private:
            friend class GameWorld;
            GameWorld* world = nullptr;
            bool tracked = false;
            int dynamicIndex = -1;
            SpatialProxy spatial;

        protected:
            Transform transform;
            bool active = true;
            EditorObjectType editorType = EditorObjectType::None;
            std::optional<PhysicsBodyDesc> physicsDesc;
            void SetPhysicsDesc(const PhysicsBodyDesc& desc) { physicsDesc = desc; }
        public:
            virtual void Draw() {}
            virtual void Update(float deltaTime) {}

            virtual bool IsDynamic() const { return false; }

            virtual bool IsRenderable() const { return true; }

            virtual const PhysicsBodyDesc* GetPhysicsDesc() const { return physicsDesc ? &*physicsDesc : nullptr; }

            virtual void OnCollision(const CollisionEvent& event) {}

            virtual BoundingBox GetBounds() const;
            virtual ~GameObject() = default;

            EditorObjectType GetEditorType() const { return editorType; }
            void SetEditorType(EditorObjectType type) { editorType = type; }

            bool IsActive() const { return active; }
            void SetActive(bool value);

            Vector3 GetPosition() const { return transform.position; }
            void SetPosition(const Vector3& position) { transform.position = position; }

            Quaternion GetRotation() const { return transform.rotation; }
            void SetRotation(const Quaternion& rotation) { transform.rotation = rotation; }

            Vector3 GetScale() const { return transform.scale; }
            void SetScale(const Vector3& scale) { transform.scale = scale; }

            SpatialProxy& Spatial() { return spatial; }
    };

    class StaticCube : public GameObject {
        private:
            Color color;

        public:
            StaticCube(Vector3 position, Quaternion rotation, Vector3 scale, Color color);

            void Draw() override;
    };

    class SpawnMarker : public GameObject {
        private:
            Color color;
        public:
            SpawnMarker(Vector3 position, Vector3 scale, Color color);

            void Draw() override;
    };

    class Target : public GameObject {
        public:
            Target(Vector3 position, Quaternion rotation, Vector3 scale);

            void Draw() override;
    };

}
