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
        public:
            GameCamera(Vector3 initialPosition, float speed, LogManager& eventLog);

            void Update(Vector2 moveInput, float deltaTime);
            void MoveCamera(Vector2 moveInput, float deltaTime);
            void Reset();

            void Begin3D();
            void End3D();
    };

}
