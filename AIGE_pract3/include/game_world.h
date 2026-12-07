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
            std::vector<GameObject*> activeDynamics;
            std::vector<GameObject*> pendingSync;
            std::vector<IWorldListener*> listeners;
            SpatialHashGrid grid;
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


            void QueryAABB(const BoundingBox& box, std::vector<GameObject*>& out) { grid.QueryAABB(box, out); }

            size_t GetActiveDynamicCount() const { return activeDynamics.size(); }
            size_t GetSpatialObjectCount() const { return grid.ObjectCount(); }
            size_t GetSpatialCellCount() const { return grid.CellCount(); }
    };

}
