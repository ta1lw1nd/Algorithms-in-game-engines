#include <algorithm>
#include "game_world.h"
#include "log_manager.h"
#include "raylib.h"

namespace Engine {
    GameWorld::GameWorld(LogManager& eventLog) : eventLog(eventLog) {}

    void GameWorld::Update(float deltaTime) {
        for (GameObject* object : updatables) {
            if (object->IsActive()) {
                object->Update(deltaTime);
            }
        }
    }

    void GameWorld::Remove(GameObject* object) {
        updatables.erase(std::remove(updatables.begin(), updatables.end(), object), updatables.end());
        objects.erase(std::remove_if(objects.begin(), objects.end(),
            [object](const std::unique_ptr<GameObject>& p) { return p.get() == object; }), objects.end());
    }

    void GameWorld::Draw(Renderer& renderer) {
        for (auto& object : objects) {
            if (object->IsActive()) {
                object->Render(renderer);
            }
        }
    }

}
