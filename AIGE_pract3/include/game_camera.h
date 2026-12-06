#pragma once
#include <raylib.h>
#include "log_manager.h"

namespace Engine {

    class GameCamera {
        private:
            LogManager& eventLog;
            Camera camera;
            float speed;
            Vector3 initialPosition;
            Vector3 resetPosition;
            Vector3 lookTarget;
            bool hasLookTarget;
            void UpdateTarget();
        public:
            GameCamera(Vector3 initialPosition, float speed, LogManager& eventLog);

            void Update(Vector2 moveInput, float deltaTime);
            void MoveCamera(Vector2 moveInput, float deltaTime);
            void Reset();

            void SetPosition(Vector3 position);
            void SetLookTarget(Vector3 target);
            void ClearLookTarget();
            Camera3D GetCamera() const { return camera; }

            void Begin3D();
            void End3D();
    };

}
