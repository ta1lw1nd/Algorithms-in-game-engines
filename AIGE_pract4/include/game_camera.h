#pragma once
#include "raylib.h"

namespace Engine {

    class FPS_Camera {
        public:
            FPS_Camera(Vector3 position = { 6.0f, 6.0f, 12.0f },
                       Vector3 lookTarget = { 0.0f, 2.0f, 0.0f },
                       float fovy = 45.0f);
            ~FPS_Camera();

            void Update(float deltaTime);
            void Reset();

            const Camera3D& GetCamera() const;

        private:
            Vector3 Forward() const;
            void LookAt(const Vector3& from, const Vector3& to);
            void ApplyToCamera();
            void SetLooking(bool enable);

            float moveSpeed = 8.0f;
            float sensitivity = 0.0025f;

            Camera3D camera;
            Vector3 position;
            Vector3 initialPosition;
            Vector3 initialTarget;

            float yaw;
            float pitch;
            bool looking;
            bool skipNextMouseDelta;
    };
}
