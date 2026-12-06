#pragma once
#include <raylib.h>
#include "spatial_hash_grid.h"

namespace Engine {

    class GameWorld;
    struct PhysicsBodyDesc;     // буде визначено у фізичній підсистемі (практикум 3, завдання 2)

    enum class EditorObjectType { None, Cube1, Cube10, PlayerSpawn, CameraSpawn };

    struct Transform {
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        Quaternion rotation = { 0.0f, 0.0f, 0.0f, 1.0f };
        Vector3 scale = { 1.0f, 1.0f, 1.0f };
    };

    class GameObject {
        private:
            friend class GameWorld;
            GameWorld* world = nullptr;     // встановлюється GameWorld::Add
            bool tracked = false;           // зареєстрований у світі як активний (сітка + список оновлення)
            int dynamicIndex = -1;          // позиція у GameWorld::activeDynamics
            SpatialProxy spatial;

        protected:
            Transform transform;
            bool active = true;
            EditorObjectType editorType = EditorObjectType::None;
        public:
            virtual void Draw() {}
            virtual void Update(float deltaTime) {}
            // Динамічні об'єкти отримують Update() щоразу, поки активні; їхній AABB перераховується у сітці щокадру.
            virtual bool IsDynamic() const { return false; }
            // Об'єкти без геометрії (менеджери) не потрапляють у просторову структуру.
            virtual bool IsRenderable() const { return true; }
            // Конфігурація фізичного тіла (форма, матеріал). nullptr - об'єкт не фізичний.
            virtual const PhysicsBodyDesc* GetPhysicsDesc() const { return nullptr; }

            virtual BoundingBox GetBounds() const;
            virtual ~GameObject() = default;

            EditorObjectType GetEditorType() const { return editorType; }
            void SetEditorType(EditorObjectType type) { editorType = type; }

            bool IsActive() const { return active; }
            void SetActive(bool value);     // повідомляє світ: додає/прибирає об'єкт зі списку оновлення і сітки

            Vector3 GetPosition() const { return transform.position; }
            void SetPosition(const Vector3& position) { transform.position = position; }

            Quaternion GetRotation() const { return transform.rotation; }
            void SetRotation(const Quaternion& rotation) { transform.rotation = rotation; }

            Vector3 GetScale() const { return transform.scale; }
            void SetScale(const Vector3& scale) { transform.scale = scale; }

            SpatialProxy& Spatial() { return spatial; }     // для SpatialHashGrid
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
