#pragma once
#include <memory>
#include <utility>
#include <vector>
#include "game_object.h"
#include "log_manager.h"

namespace Engine {

    class GameWorld {
        private:
            LogManager& eventLog;
            std::vector<std::unique_ptr<GameObject>> objects;
            std::vector<GameObject*> updatables;
            bool isEditorMode;
        public:
            GameWorld(LogManager& eventLog);

            template <typename T, typename... Args>
            T& Add(Args&&... args) {
                auto object = std::make_unique<T>(std::forward<Args>(args)...);
                T& reference = *object;
                if (reference.IsDynamic()) {
                    updatables.push_back(&reference);
                }
                objects.push_back(std::move(object));
                return reference;
            }

            void Update(float deltaTime);
            void Draw();
            void ToggleEditorMode();
    };

}
