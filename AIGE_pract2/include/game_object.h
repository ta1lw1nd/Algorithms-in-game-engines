#pragma once
#include <raylib.h>
#include <vector>

namespace Engine {

    class Renderer;

    enum class EditorObjectType { None, Cube1, Cube10, PlayerSpawn, CameraSpawn };

    struct Transform {
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        Quaternion rotation = { 0.0f, 0.0f, 0.0f, 1.0f };
        Vector3 scale = { 1.0f, 1.0f, 1.0f };
    };

    class GameObject {
        protected:
            Transform transform;
            BoundingBox bounds{};
            bool active = true;
            EditorObjectType editorType = EditorObjectType::None;
        public:
            virtual void Draw() {}
            virtual void Update(float deltaTime) {}
            virtual bool IsDynamic() const { return false; }

            // AABB у світових координатах (для відсікання за пірамідою видимості)
            virtual BoundingBox GetBounds() const;
            // Подати об'єкт на рендер: Draw() викликається лише якщо об'єкт видимий
            virtual void Render(Renderer& renderer);
            virtual ~GameObject() = default;

            EditorObjectType GetEditorType() const { return editorType; }
            void SetEditorType(EditorObjectType type) { editorType = type; }

            bool IsActive() const { return active; }
            void SetActive(bool value) { active = value; }

            Vector3 GetPosition() const { return transform.position; }
            void SetPosition(const Vector3& position) { transform.position = position; }

            Quaternion GetRotation() const { return transform.rotation; }
            void SetRotation(const Quaternion& rotation) { transform.rotation = rotation; }

            Vector3 GetScale() const { return transform.scale; }
            void SetScale(const Vector3& scale) { transform.scale = scale; }
    };

    class StaticCube : public GameObject {
        private:
            Color color;

        public:
            StaticCube(Vector3 position, Quaternion rotation, Vector3 scale, Color color);

            void Draw() override;
    };

    class Platform : public GameObject {
        private:
            std::vector<StaticCube> cubes;
            int gridX;
            int gridZ;
            float cubeSize;
            Color color1;
            Color color2;
        public:
            Platform(int gridX, int gridZ, float cubeSize, Color color1, Color color2);

            void Draw() override;
            void Render(Renderer& renderer) override;   // відсікання кожного куба окремо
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
