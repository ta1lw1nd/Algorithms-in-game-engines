#include <raylib.h>
#include "game_camera.h"
#include "animated_character.h"
#include "input.h"

int main(){
    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "AIGE practice 4 - skeletal animation");

    Engine::FPS_Camera fpsCamera({ 6.0f, 6.0f, 12.0f }, { 0.0f, 2.0f, 0.0f });

    Engine::AnimatedCharacter character;
    if (!character.Load("resources/robot.glb", "resources/robot.glb")) {
        CloseWindow();
        return 1;
    }

    bool showSkeleton = false;
    SetTargetFPS(0);

    while (!WindowShouldClose())
    {
        //UPDATE
        float deltaTime = GetFrameTime();
        fpsCamera.Update(deltaTime);

        if (IsKeyPressed(keyMap.animationPauseToggle)) character.TogglePause();
        if (IsKeyPressed(keyMap.animationNextClip)) character.NextClip();
        if (IsKeyPressed(keyMap.animationPreviousClip)) character.PreviousClip();
        if (IsKeyPressed(keyMap.skeletonDrawToggle)) showSkeleton = !showSkeleton;

        character.Update(deltaTime);

        //DRAW
        BeginDrawing();

        ClearBackground({250, 250, 250, 255});

        BeginMode3D(fpsCamera.GetCamera());
        DrawGrid(20, 1.0f);
        if (showSkeleton) character.DrawSkeleton();
        else character.Draw();
        EndMode3D();

        DrawFPS(10, 10);
        DrawText("Hold RMB: look + fly | WASD move | R reset", 10, 35, 18, DARKGRAY);
        DrawText("P pause | Q prev clip | E next clip | B skeleton / mesh", 10, 60, 18, DARKGRAY);
        DrawText(TextFormat("Clip %d / %d: %s", character.GetClipIndex() + 1, character.GetClipCount(), character.GetClipName()), 10, 85, 18, DARKGRAY);

        EndDrawing();
    }

    character.Unload();
    CloseWindow();

    return 0;
}
