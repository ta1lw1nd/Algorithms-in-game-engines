#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include "aabb_bvh.h"
#include "game_world.h"
#include "physics_collision.h"
#include "physics_types.h"

namespace Engine {

    // Фізична підсистема. Підключається до ігрового світу як слухач (GameWorld::AddListener):
    //  - тіла створюються/видаляються/вмикаються синхронно з ігровими об'єктами (GetPhysicsDesc);
    //  - крок симуляції виконується в OnUpdate, тобто в основному циклі разом зі світом;
    //  - після кроку трансформації тіл записуються назад в ігрові об'єкти.
    class PhysicsWorld : public IWorldListener {
        public:
            struct Settings {
                Vector3 gravity = { 0.0f, -9.81f, 0.0f };
                float fixedStep = 1.0f / 120.0f;
                int maxSubSteps = 8;
                int solverIterations = 12;
                float baumgarte = 0.2f;             // коефіцієнт корекції проникнення
                float slop = 0.005f;                // допустиме проникнення
                float restitutionThreshold = 1.0f;  // нижче цієї швидкості зіткнення непружні
                float linearDamping = 0.01f;
                float angularDamping = 0.05f;
            };

            struct Stats {
                int bodies = 0;
                int pairs = 0;
                int contacts = 0;
                int steps = 0;
                int bvhNodes = 0;
            };

            using EventHandler = std::function<void(const CollisionEvent&)>;
            using RaycastCallback = std::function<void(const RaycastHit&)>;

        private:
            struct Contact {
                int a, b;
                int pair;
                Vector3 point, normal;
                float depth;
                Vector3 ra, rb;
                float normalMass, targetVelocity, impulse;
                Vector3 tangent[2];
                float tangentMass[2], tangentImpulse[2], friction;
            };

            struct PairInfo {
                GameObject* a;
                GameObject* b;
                uint32_t idA, idB;
                Vector3 point, normal;
                float impulse;
            };

            struct RaycastRequest {
                Ray ray;
                float maxDistance;
                RaycastCallback callback;
            };

            Settings settings;
            Stats stats;
            std::vector<RigidBody> bodies;
            std::unordered_map<GameObject*, size_t> index;
            uint32_t nextId = 1;

            AabbBvh bvh;
            bool bvhDirty = true;
            std::vector<std::pair<int, int>> pairs;
            std::vector<Contact> contacts;
            std::unordered_map<uint64_t, PairInfo> currentPairs;
            std::unordered_map<uint64_t, PairInfo> previousPairs;

            std::vector<CollisionEvent> events;
            std::vector<EventHandler> handlers;
            std::vector<RaycastRequest> raycastRequests;

            float accumulator = 0.0f;
            float phaseMs[8] = {};

            RigidBody* Find(GameObject* object);
            void Refresh(RigidBody& body);
            void SyncFromObject(RigidBody& body);
            void RebuildBvh();

            void IntegrateForces(float dt);
            void BroadPhase();
            void NarrowPhase();
            void Solve(float dt);
            void IntegratePositions(float dt);
            void GenerateEvents();
            void WriteBack();
            void DispatchEvents();
            void ProcessRaycasts();
            void ReportPhases();
        public:
            PhysicsWorld();
            explicit PhysicsWorld(const Settings& settings);

            // IWorldListener
            void OnObjectAdded(GameObject& object) override;
            void OnObjectRemoved(GameObject& object) override;
            void OnObjectActivated(GameObject& object) override;
            void OnObjectDeactivated(GameObject& object) override;
            void OnUpdate(float deltaTime) override;

            // Один фіксований крок симуляції (OnUpdate викликає його 0..maxSubSteps разів за кадр).
            void Step(float dt);

            // Сила діє протягом кадру, в якому викликано ApplyForce (Δv = F/m * dt кадру);
            // імпульс змінює швидкість миттєво (Δv = J/m).
            void ApplyForce(GameObject* object, Vector3 force);
            void ApplyForceAtPoint(GameObject* object, Vector3 force, Vector3 worldPoint);
            void ApplyImpulse(GameObject* object, Vector3 impulse);
            void ApplyImpulseAtPoint(GameObject* object, Vector3 impulse, Vector3 worldPoint);
            Vector3 GetLinearVelocity(GameObject* object);
            void SetLinearVelocity(GameObject* object, Vector3 velocity);

            // Події зіткнень (Begin/End) диспетчеризуються після кроку: у глобальні обробники
            // та в GameObject::OnCollision обох учасників.
            void AddEventHandler(EventHandler handler) { handlers.push_back(std::move(handler)); }

            // Запит на перетин з променем: виконується наприкінці наступного OnUpdate.
            void RequestRaycast(Ray ray, float maxDistance, RaycastCallback callback);
            // Негайний запит.
            RaycastHit Raycast(Ray ray, float maxDistance);

            const Stats& GetStats() const { return stats; }
            const Settings& GetSettings() const { return settings; }
    };

}
