#include <stdio.h>
#include "game_world.h"
#include "log_manager.h"
#include "raylib.h"
#include <input.h>

namespace Engine {
    GameWorld::GameWorld(LogManager& eventLog) : eventLog(eventLog) {
        isEditorMode = false;
    };

    void GameWorld::Update(float deltaTime) {
        for (GameObject* object : updatables) {
            if (object->IsActive()) {
                object->Update(deltaTime);
            }
        }
        if(IsKeyPressed(keyMap.editorModeToggle)) {
            ToggleEditorMode();
        }
    }

    void GameWorld::ToggleEditorMode() {
        isEditorMode = !isEditorMode;
        eventLog.AddLog("Editor mode: " + std::to_string(isEditorMode));
    }

    void GameWorld::Draw() {
        for (auto& object : objects) {
            if (object->IsActive()) {
                object->Draw();
            }
        }
    }

}
