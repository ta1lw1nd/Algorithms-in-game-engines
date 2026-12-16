#include <raylib.h>
#include "game_camera.h"
#include "animated_character.h"
#include "raylib_animated_character.h"
#include "pose_comparison.h"
#include "input.h"

int main(){
    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "AIGE practice 4 - skeletal animation");

    Engine::FPS_Camera fpsCamera({ 6.0f, 6.0f, 12.0f }, { 0.0f, 2.0f, 0.0f });

    Engine::AnimatedCharacter ownRobot;
    Engine::RaylibAnimatedCharacter raylibRobot;

    bool loadedOk = ownRobot.Load("resources/robot.glb", "resources/robot.glb");
    if (loadedOk) loadedOk = raylibRobot.Load("resources/robot.glb", "resources/robot.glb");
    if (!loadedOk) {
        ownRobot.Unload();
        raylibRobot.Unload();
        CloseWindow();
        return 1;
    }

    ownRobot.SetPosition({ -2.0f, 0.0f, 0.0f });
    raylibRobot.SetPosition({ 2.0f, 0.0f, 0.0f });

    Engine::PoseComparison comparison;

    const float testDelay = 0.15f;
    int delayMode = 0; // 0 - off, 1 - whole skeleton, 2 - selected bone branch
    int testBone = 0;

    bool showSkeleton = false;
    SetTargetFPS(0);

    while (!WindowShouldClose())
    {
        //UPDATE
        float deltaTime = GetFrameTime();
        fpsCamera.Update(deltaTime);

        if (IsKeyPressed(keyMap.animationPauseToggle)) {
            ownRobot.TogglePause();
            raylibRobot.TogglePause();
        }
        if (IsKeyPressed(keyMap.animationNextClip)) {
            ownRobot.NextClip();
            raylibRobot.NextClip();
        }
        if (IsKeyPressed(keyMap.animationPreviousClip)) {
            ownRobot.PreviousClip();
            raylibRobot.PreviousClip();
        }
        if (IsKeyPressed(keyMap.skeletonDrawToggle)) showSkeleton = !showSkeleton;

        bool clipChanged = IsKeyPressed(keyMap.animationNextClip) || IsKeyPressed(keyMap.animationPreviousClip);

        int boneCount = ownRobot.GetModel().skeleton.boneCount;
        bool delayChanged = false;
        if (IsKeyPressed(keyMap.testDelayCycle)) {
            delayMode = (delayMode + 1) % 3;
            delayChanged = true;
        }
        if (IsKeyPressed(keyMap.testBoneNext)) {
            testBone = (testBone + 1) % boneCount;
            delayChanged = true;
        }
        if (IsKeyPressed(keyMap.testBonePrevious)) {
            testBone = (testBone - 1 + boneCount) % boneCount;
            delayChanged = true;
        }
        if (delayChanged) {
            ownRobot.SetTestDelay(delayMode == 2 ? testBone : -1, delayMode == 0 ? 0.0f : testDelay);
        }

        ownRobot.Update(deltaTime);
        raylibRobot.Update(deltaTime);

        if (clipChanged) comparison.Reset();
        comparison.Update(ownRobot, raylibRobot, deltaTime);

        //DRAW
        BeginDrawing();

        ClearBackground(RAYWHITE);

        BeginMode3D(fpsCamera.GetCamera());
        DrawGrid(20, 1.0f);
        if (showSkeleton) {
            comparison.Draw(ownRobot, raylibRobot);
            raylibRobot.DrawSkeleton(BLUE);
        }
        else {
            ownRobot.Draw();
            raylibRobot.Draw();
        }
        EndMode3D();

        Vector3 ownLabelPos = ownRobot.GetPosition();
        Vector3 raylibLabelPos = raylibRobot.GetPosition();
        ownLabelPos.y = 4.5f;
        raylibLabelPos.y = 4.5f;
        Vector2 ownLabel = GetWorldToScreen(ownLabelPos, fpsCamera.GetCamera());
        Vector2 raylibLabel = GetWorldToScreen(raylibLabelPos, fpsCamera.GetCamera());
        DrawText("Own implementation", (int)ownLabel.x - 80, (int)ownLabel.y, 20, DARKGREEN);
        DrawText("raylib6 implementation", (int)raylibLabel.x - 90, (int)raylibLabel.y, 20, DARKBLUE);

        DrawFPS(10, 10);
        DrawText("Hold RMB: look + fly | WASD move | R reset", 10, 35, 18, DARKGRAY);
        DrawText("P pause | Q prev clip | E next clip | B capsules / mesh", 10, 60, 18, DARKGRAY);
        DrawText(TextFormat("Clip %d / %d: %s", ownRobot.GetClipIndex() + 1, ownRobot.GetClipCount(), ownRobot.GetClipName()), 10, 85, 18, DARKGRAY);

        comparison.DrawPanel(ownRobot, GetScreenWidth() - 430, 10);

        const char* modeName = delayMode == 0 ? "off" : delayMode == 1 ? "whole skeleton" : "bone branch";
        DrawText(TextFormat("L test delay: %s | Z/X bone: %s", modeName,
                            ownRobot.GetModel().skeleton.bones[testBone].name), 10, 110, 18, MAROON);

        EndDrawing();
    }

    ownRobot.Unload();
    raylibRobot.Unload();
    CloseWindow();

    return 0;
}
