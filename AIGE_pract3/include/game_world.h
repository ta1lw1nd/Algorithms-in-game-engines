#pragma once
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>
#include "game_object.h"
#include "log_manager.h"
#include "renderer.h"
#include "spatial_hash_grid.h"

namespace Engine {

    // Точка розширення для підсистем, що слідкують за станом світу (фізика у завданні 2).
    // Фізичний світ реалізує цей інтерфейс: додає/видаляє тіла синхронно з ігровими об'єктами
    // і робить крок симуляції в OnUpdate (після Update об'єктів, до оновлення просторової сітки).
    class IWorldListener {
        public:
            virtual ~IWorldListener() = default;
            virtual void OnObjectAdded(GameObject& object) {}
            virtual void OnObjectRemoved(GameObject& object) {}
            virtual void OnObjectActivated(GameObject& object) {}
            virtual void OnObjectDeactivated(GameObject& object) {}
            virtual void OnUpdate(float deltaTime) {}
    };

    class GameWorld {
        private:
            friend class GameObject;

            LogManager& eventLog;
            std::vector<std::unique_ptr<GameObject>> objects;
            std::vector<GameObject*> activeDynamics;        // лише активні динамічні об'єкти
            std::vector<GameObject*> pendingSync;           // зміни активності під час циклу Update
            std::vector<IWorldListener*> listeners;
            SpatialHashGrid grid;                           // лише активні об'єкти з геометрією
            FrustumQueryResult frustumResult;
            bool updating = false;

            void Register(GameObject& object);
            void Sync(GameObject& object);
            void Activate(GameObject& object);
            void Deactivate(GameObject& object);
            void OnActiveChanged(GameObject* object);
        public:
            explicit GameWorld(LogManager& eventLog, float cellSize = 16.0f);

            template <typename T, typename... Args>
            T& Add(Args&&... args) {
                auto object = std::make_unique<T>(std::forward<Args>(args)...);
                T& reference = *object;
                objects.push_back(std::move(object));
                Register(reference);
                return reference;
            }

            void Update(float deltaTime);
            void Draw(Renderer& renderer);
            void Remove(GameObject* object);

            void AddListener(IWorldListener* listener) { listeners.push_back(listener); }
            void RemoveListener(IWorldListener* listener) { listeners.erase(std::remove(listeners.begin(), listeners.end(), listener), listeners.end()); }

            // Кандидати для broad phase / запитів: активні об'єкти, AABB яких перетинає box.
            void QueryAABB(const BoundingBox& box, std::vector<GameObject*>& out) { grid.QueryAABB(box, out); }

            size_t GetActiveDynamicCount() const { return activeDynamics.size(); }
            size_t GetSpatialObjectCount() const { return grid.ObjectCount(); }
            size_t GetSpatialCellCount() const { return grid.CellCount(); }
    };

}
