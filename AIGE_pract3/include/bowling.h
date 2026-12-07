#pragma once
#include <vector>
#include <raylib.h>
#include "game_camera.h"
#include "game_world.h"
#include "log_manager.h"
#include "physics_prop.h"
#include "physics_world.h"

namespace Engine {

    enum class BowlingVariant { Small, Large };     // мала куля + 10 кеглів / велика куля + 100 кеглів

    // Демонстраційна гра в боулінг для перевірки фізичної підсистеми.
    class BowlingScene {
        private:
            GameWorld& world;
            PhysicsWorld& physics;
            GameCamera& camera;
            LogManager& eventLog;

            Model cubeModel;
            Model sphereModel;

            std::vector<GameObject*> objects;       // усе, що створила сцена (для Clear)
            std::vector<PhysicsProp*> pins;
            PhysicsProp* ground = nullptr;
            PhysicsProp* ball = nullptr;

            BowlingVariant variant = BowlingVariant::Small;
            float ballMass = 1.0f;
            float ballRadius = 0.5f;
            float shotSpeed = 10.0f;
            int shots = 0;
            int ballPinContacts = 0;

            bool aimValid = false;
            Vector3 aimOrigin = { 0, 0, 0 };
            RaycastHit aimHit;

            void Clear();
            void AddPin(Vector3 position);
            int CountFallenPins() const;
        public:
            BowlingScene(GameWorld& world, PhysicsWorld& physics, GameCamera& camera, LogManager& eventLog);
            ~BowlingScene();
            BowlingScene(const BowlingScene&) = delete;
            BowlingScene& operator=(const BowlingScene&) = delete;

            void Build(BowlingVariant variant);
            void Update(float deltaTime);       // введення + запит променя для прицілу
            // Миттєвий імпульс кулі вздовж променя від камери до кулі.
            void Shoot();

            void Draw3D();
            void DrawUI();

            int GetFallenPins() const { return CountFallenPins(); }
            int GetPinCount() const { return (int)pins.size(); }
            Vector3 GetBallPosition() const { return ball->GetPosition(); }
    };

}
