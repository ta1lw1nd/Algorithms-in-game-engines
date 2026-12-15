#pragma once
#include <raylib.h>

namespace Engine {

    struct Transform {
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        Quaternion rotation = { 0.0f, 0.0f, 0.0f, 1.0f };
        Vector3 scale = { 1.0f, 1.0f, 1.0f };
    };

    class GameObject {
        public:
            virtual ~GameObject();

            virtual void Draw();
            virtual void Update(float deltaTime);

            Vector3 GetPosition() const;
            void SetPosition(const Vector3& position);

            Quaternion GetRotation() const;
            void SetRotation(const Quaternion& rotation);

            Vector3 GetScale() const;
            void SetScale(const Vector3& scale);

        protected:
            Transform transform;
    };
}
