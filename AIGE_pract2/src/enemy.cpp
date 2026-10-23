#include "enemy.h"
#include <cmath>
#include <string>
#include <raymath.h>
#include "utils.h"

namespace Engine {

    Enemy::Enemy(LogManager& eventLog, const EnemyModel& assets)
        : eventLog(eventLog), assets(assets), speed(0.0f), color(WHITE), targetPosition({ 0.0f, 0.0f, 0.0f }) {
        active = false;
    }

    void Enemy::Spawn(Vector3 spawnPosition, Vector3 targetPosition, Quaternion rotation, Vector3 scale, float speed, Color color) {
        eventLog.AddLog("Enemy spawned");
        transform.position = spawnPosition;
        transform.rotation = rotation;
        transform.scale = scale;
        this->targetPosition = targetPosition;
        this->speed = speed;
        this->color = color;
        FaceTarget();
        active = true;
    }

    void Enemy::FaceTarget() {
        Vector3 direction = Vector3Subtract(targetPosition, transform.position);
        direction.y = 0.0f;
        if (Vector3LengthSqr(direction) < 1e-6f) return;
        float yaw = atan2f(direction.x, direction.z) + assets.forwardYawOffsetDeg * DEG2RAD;
        transform.rotation = QuaternionFromAxisAngle({ 0.0f, 1.0f, 0.0f }, yaw);
    }

    void Enemy::Draw() {
        Vector3 axis;
        float angle;
        QuaternionToAxisAngle(transform.rotation, &axis, &angle);
        Vector3 drawScale = Vector3Scale(transform.scale, assets.unitScale);
        Vector3 offset = Vector3RotateByQuaternion(Vector3Multiply(assets.center, drawScale), transform.rotation);
        Vector3 position = Vector3Subtract(transform.position, offset);
        DrawModelEx(assets.model, position, axis, angle * RAD2DEG, drawScale, color);
    }

    // Модель нормалізована (найбільша сторона = 1) і масштабується на scale, центр моделі = position.
    // Обертання лише навколо Y, тому по XZ беремо радіус із запасом sqrt(2).
    BoundingBox Enemy::GetBounds() const {
        float m = fmaxf(transform.scale.x, fmaxf(transform.scale.y, transform.scale.z));
        float h = m * 0.5f;
        float r = h * 1.4143f;
        Vector3 p = transform.position;
        return { { p.x - r, p.y - h, p.z - r }, { p.x + r, p.y + h, p.z + r } };
    }

    void Enemy::Update(float deltaTime) {
        FaceTarget();
        MoveTowardsTarget(deltaTime);
    }

    void Enemy::MoveTowardsTarget(float deltaTime) {
        Vector3 direction = targetPosition - transform.position;
        float distance = Vector3Length(direction);
        if (distance > 0.5f) {
            Vector3 normalizedDirection = Vector3Normalize(direction);
            transform.position += normalizedDirection * speed * deltaTime;
        } else {
            eventLog.AddLog("Enemy reached target");
            active = false;
        }
    }

    EnemyManager::EnemyManager(GameWorld& world, LogManager& eventLog, const char* modelPath, const char* albedoPath, Vector3 centerPosition, Vector3 targetPosition, float spawnPeriod, int maxEnemies, float spawnRadius, float minSpeed, float maxSpeed)
        : eventLog(eventLog), centerPosition(centerPosition), targetPosition(targetPosition), spawnPeriod(spawnPeriod), spawnTimer(0.0f), spawnRadius(spawnRadius), minSpeed(minSpeed), maxSpeed(maxSpeed) {
            assets.model = LoadModel(modelPath);

        if (albedoPath != nullptr && FileExists(albedoPath)) {
            assets.albedo = LoadTexture(albedoPath);
            if (assets.albedo.id != 0) {
                GenTextureMipmaps(&assets.albedo);
                SetTextureFilter(assets.albedo, TEXTURE_FILTER_TRILINEAR);
                for (int i = 0; i < assets.model.materialCount; ++i) {
                    SetMaterialTexture(&assets.model.materials[i], MATERIAL_MAP_ALBEDO, assets.albedo);
                }
                assets.hasAlbedo = true;
                eventLog.AddLog("Enemy albedo loaded");
            }
        }
        if (!assets.hasAlbedo) {
            eventLog.AddLog("Enemy albedo NOT loaded, using default material");
        }

        BoundingBox box = GetModelBoundingBox(assets.model);
        Vector3 size = Vector3Subtract(box.max, box.min);
        float maxSide = fmaxf(size.x, fmaxf(size.y, size.z));
        assets.unitScale = maxSide > 0.0f ? 1.0f / maxSide : 1.0f;
        assets.center = Vector3Scale(Vector3Add(box.min, box.max), 0.5f);

        int triangles = 0;
        for (int i = 0; i < assets.model.meshCount; ++i) {
            triangles += assets.model.meshes[i].triangleCount;
        }
        eventLog.AddLog("Enemy model triangles: " + std::to_string(triangles));

        pool.reserve(maxEnemies);
        for (int i = 0; i < maxEnemies; ++i) {
            pool.push_back(&world.Add<Enemy>(eventLog, assets));
        }
    }

    EnemyManager::~EnemyManager() {
        UnloadModel(assets.model);
        if (assets.hasAlbedo) UnloadTexture(assets.albedo);
    }

    Color EnemyManager::calculateColor() {
        return { (unsigned char)GetRandomValue(0, 255), (unsigned char)GetRandomValue(0, 255), (unsigned char)GetRandomValue(0, 255), 255 };
    }

    float EnemyManager::calculateSpeed() {
        return GetRandomFloat(minSpeed, maxSpeed);
    }

    Vector3 EnemyManager::calculateSpawnPosition() {
        float angle = GetRandomFloat(0, 360) * DEG2RAD;
        float distance = spawnRadius;
        return { centerPosition.x + distance * cosf(angle), 15.0f, centerPosition.z + distance * sinf(angle) };
    }

    void EnemyManager::SpawnEnemy() {
        for (Enemy* enemy : pool) {
            if (!enemy->IsActive()) {
                enemy->Spawn(calculateSpawnPosition(), targetPosition, { 0.0f, 0.0f, 0.0f, 1.0f }, { 15.0f, 15.0f, 15.0f }, calculateSpeed(), WHITE);
                spawnTimer = 0.0f;
                return;
            }
        }
    }

    void EnemyManager::Update(float deltaTime) {
        spawnTimer += deltaTime;
        if (spawnTimer >= spawnPeriod) {
            SpawnEnemy();
        }
    }

}
