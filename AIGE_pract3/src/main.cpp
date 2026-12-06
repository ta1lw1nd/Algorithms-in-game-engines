#include <raylib.h>
#include <string>
#include <input.h>
#include "utils.h"
#include "profiler.h"
#include "log_manager.h"
#include "game_object.h"
#include "game_world.h"
#include "game_camera.h"
#include "enemy.h"
#include "editor.h"
#include "renderer.h"
#include "platform.h"
#include "physics_world.h"

using namespace Engine;

int main() {
    LogManager eventLog(3.0f);
    bool toDrawLog = true;
    bool toDrawScopeMarkers = true;
    const unsigned int screenWidth = 1600;
    const unsigned int screenHeight = 900;
    int targetFPS = 5000;
    InitWindow(screenWidth, screenHeight, "AIGE_pract2");
    SetTargetFPS(targetFPS);

    eventLog.AddLog("Game window initialized successfully");

    {
        GameCamera camera({ 0.0f, 50.0f, 100.0f }, 100.0f, eventLog);
        GameWorld world(eventLog, 16.0f);   // розмір комірки хешованої сітки
    PhysicsWorld physics;                // фізика працює в основному циклі разом зі світом (GameWorld::Update -> OnUpdate)
    world.AddListener(&physics);

        CreatePlatform(world, 100, 100, 1.0f, Color{ 150, 150, 150, 255 }, Color{ 175, 175, 175, 255 });
        Target& target = world.Add<Target>(Vector3{ 0.0f, 1.0f, 0.0f }, Quaternion{ 0.0f, 0.0f, 0.0f, 1.0f }, Vector3{ 1.0f, 2.0f, 1.0f });
        world.Add<EnemyManager>(world, eventLog, "resources/enemy.obj", "resources/enemy_albedo.png", Vector3{ 0.0f, 0.0f, 0.0f }, target.GetPosition(), 0.1f, 100, 50.0f, 1.0f, 5.0f);

        Renderer renderer;
        LevelEditor editor(world, camera, eventLog, "level.map");
        if (FileExists("level.map")) editor.Load();

        while (!WindowShouldClose()) {
            Profiler::BeginFrame();
            ScopeMarker frameMarker("Frame", "Frame");

            float deltaTime = GetFrameTime();
            if (IsKeyPressed(keyMap.debugLogToggle)) {
                toDrawLog = !toDrawLog;
            }
            if (IsKeyPressed(keyMap.debugScopeMarkerToggle)) {
                toDrawScopeMarkers = !toDrawScopeMarkers;
            }

            if (IsKeyPressed(keyMap.cullingToggle)) {
                renderer.ToggleCulling();
                eventLog.AddLog(std::string("Frustum culling: ") + (renderer.IsCullingEnabled() ? "ON" : "OFF"));
            }
            if (IsKeyPressed(keyMap.rendererDebugToggle)) {
                renderer.ToggleDebug();
            }

            {
                ScopeMarker marker("Editor", "Update");
                editor.Update();
            }

            {
                ScopeMarker marker("Camera", "Update");
                camera.Update(moveInput(), deltaTime);
            }

            {
                ScopeMarker marker("World", "Update");
                world.Update(deltaTime);
            }
            eventLog.Update(deltaTime);

            {
                ScopeMarker marker("Frustum", "Render");
                renderer.BeginFrame(camera.GetCamera());
            }

            BeginDrawing();
            ClearBackground({ 40, 50, 70, 255 });
            camera.Begin3D();

            {
                ScopeMarker marker("World", "Render");
                world.Draw(renderer);
            }

            editor.Draw3D();
            camera.End3D();
            editor.DrawUI();
            renderer.DrawDebug(screenWidth - 15.0f, screenHeight - 15.0f);
            if (toDrawLog) eventLog.Draw(15.0f, 15.0f, "SYSTEM LOG");
            if (toDrawScopeMarkers) Profiler::Draw(screenWidth - 15.0f, 15.0f, "PROFILER");

            {
                ScopeMarker marker("End Drawing", "Render");
                EndDrawing();
            }
        }
    }

    CloseWindow();
    return 0;
}
