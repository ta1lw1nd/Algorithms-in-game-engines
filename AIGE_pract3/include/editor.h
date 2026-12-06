#pragma once
#include <raylib.h>
#include <vector>
#include <string>
#include "game_object.h"
#include "game_world.h"
#include "game_camera.h"
#include "log_manager.h"

namespace Engine {


    class LevelEditor {
        private:
            GameWorld& world;
            GameCamera& camera;
            LogManager& eventLog;
            std::string mapPath;

            bool enabled;
            EditorObjectType current;
            std::vector<GameObject*> placed;
            GameObject* playerSpawn;
            GameObject* cameraSpawn;

            bool hasPreview;
            Vector3 previewPosition;
            GameObject* hovered;

            GameObject* Place(EditorObjectType type, Vector3 position);
            void Remove(GameObject* object);
            void ClearAll();

            BoundingBox BoxOf(const GameObject* object) const;
            bool ComputePlacement(const Ray& ray, Vector3 size, Vector3& outPosition) const;
            GameObject* PickObject(const Ray& ray) const;

        public:
            LevelEditor(GameWorld& world, GameCamera& camera, LogManager& eventLog, const char* mapPath = "level.map");

            void Update();
            void Draw3D();
            void DrawUI();

            bool Save();
            bool Load();
            bool IsEnabled() const { return enabled; }
    };

}
