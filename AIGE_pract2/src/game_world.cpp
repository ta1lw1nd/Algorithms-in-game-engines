#include "game_world.h"

namespace Engine {

    void GameWorld::Update(float deltaTime) {
        for (GameObject* object : updatables) {
            if (object->IsActive()) {
                object->Update(deltaTime);
            }
        }
    }

    void GameWorld::Draw() {
        for (auto& object : objects) {
            if (object->IsActive()) {
                object->Draw();
            }
        }
    }

}
