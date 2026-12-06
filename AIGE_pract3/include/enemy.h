#pragma once
#include <raylib.h>
#include <vector>
#include "game_object.h"
#include "game_world.h"
#include "log_manager.h"

namespace Engine {

    struct EnemyModel {
        Model model{};
        Texture2D albedo{};
        bool hasAlbedo = false;
        float forwardYawOffsetDeg = 90.0f;
        Vector3 center = { 0.0f, 0.0f, 0.0f };
        float unitScale = 1.0f;
    };

    class Enemy : public GameObject {
        private:
            LogManager& eventLog;
            const EnemyModel& assets;
            float speed;
            Color color;
            Vector3 targetPosition;
        public:
            Enemy(LogManager& eventLog, const EnemyModel& assets);

            void Spawn(Vector3 spawnPosition, Vector3 targetPosition, Quaternion rotation, Vector3 scale, float speed, Color color);

            void Draw() override;
            void Update(float deltaTime) override;
            bool IsDynamic() const override { return true; }
            BoundingBox GetBounds() const override;

            void MoveTowardsTarget(float deltaTime);
            void FaceTarget();
    };

    class EnemyManager : public GameObject {
        private:
            LogManager& eventLog;
            EnemyModel assets;
            std::vector<Enemy*> pool;
            Vector3 centerPosition;
            Vector3 targetPosition;
            float spawnPeriod;
            float spawnTimer;
            float spawnRadius;
            float minSpeed;
            float maxSpeed;
        public:
            EnemyManager(GameWorld& world, LogManager& eventLog, const char* modelPath, const char* albedoPath, Vector3 centerPosition, Vector3 targetPosition, float spawnPeriod, int maxEnemies, float spawnRadius, float minSpeed, float maxSpeed);
            EnemyManager(const EnemyManager&) = delete;
            EnemyManager& operator=(const EnemyManager&) = delete;
            ~EnemyManager() override;

            Color calculateColor();
            float calculateSpeed();
            Vector3 calculateSpawnPosition();

            void SpawnEnemy();
            void Update(float deltaTime) override;
            bool IsDynamic() const override { return true; }
            bool IsRenderable() const override { return false; }
    };

}
