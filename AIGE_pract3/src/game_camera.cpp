#include "game_camera.h"
#include <input.h>

namespace Engine {

    GameCamera::GameCamera(Vector3 initialPosition, float speed, LogManager& eventLog) : eventLog(eventLog), speed(speed), initialPosition(initialPosition), resetPosition(initialPosition), lookTarget({ 0.0f, 0.0f, 0.0f }), hasLookTarget(false) {
        camera.position = resetPosition;
        camera.target = { 0.0f, 0.0f, 0.0f };
        UpdateTarget();
        camera.up = { 0.0f, 1.0f, 0.0f };
        camera.fovy = 60.0f;
        camera.projection = CAMERA_PERSPECTIVE;
    }

    void GameCamera::Update(Vector2 moveInput, float deltaTime) {
        MoveCamera(moveInput, deltaTime);
        if (IsKeyPressed(keyMap.cameraResetPosition)) {
            Reset();
        }
    }

    void GameCamera::MoveCamera(Vector2 moveInput, float deltaTime) {
        camera.position.x += moveInput.x * speed * deltaTime;
        camera.position.z += moveInput.y * speed * deltaTime;

        UpdateTarget();
    }

    void GameCamera::UpdateTarget() {
        if (hasLookTarget) {
            camera.target = lookTarget;
        } else {
            camera.target.x = camera.position.x - initialPosition.x;
            camera.target.z = camera.position.z - initialPosition.z;
        }
    }

    void GameCamera::SetPosition(Vector3 position) {
        camera.position = position;
        resetPosition = position;
        UpdateTarget();
    }

    void GameCamera::SetLookTarget(Vector3 target) {
        lookTarget = target;
        hasLookTarget = true;
        UpdateTarget();
    }

    void GameCamera::ClearLookTarget() {
        hasLookTarget = false;
        UpdateTarget();
    }

    void GameCamera::Reset() {
        eventLog.AddLog("Camera reset");
        camera.position = initialPosition;
        camera.target = { 0.0f, 0.0f, 0.0f };
    }

    void GameCamera::Begin3D() {
        BeginMode3D(camera);
    }

    void GameCamera::End3D() {
        EndMode3D();
    }

}
