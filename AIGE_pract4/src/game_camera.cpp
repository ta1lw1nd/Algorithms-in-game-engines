#include "game_camera.h"
#include "raymath.h"
#include "input.h"
#include <cmath>

namespace Engine {

    FPS_Camera::FPS_Camera(Vector3 position, Vector3 lookTarget, float fovy)
        : camera{}, position(position), initialPosition(position), initialTarget(lookTarget),
          yaw(0.0f), pitch(0.0f), looking(false), skipNextMouseDelta(false) {
        camera.fovy = fovy;
        camera.projection = CAMERA_PERSPECTIVE;
        camera.up = { 0.0f, 1.0f, 0.0f };
        Reset();
    }

    FPS_Camera::~FPS_Camera() {
        if (looking) EnableCursor();
    }

    Vector3 FPS_Camera::Forward() const {
        return { cosf(pitch) * cosf(yaw), sinf(pitch), cosf(pitch) * sinf(yaw) };
    }

    void FPS_Camera::LookAt(const Vector3& from, const Vector3& to) {
        Vector3 dir = Vector3Normalize(Vector3Subtract(to, from));
        yaw = atan2f(dir.z, dir.x);
        pitch = asinf(Clamp(dir.y, -1.0f, 1.0f));
    }

    void FPS_Camera::ApplyToCamera() {
        camera.position = position;
        camera.target = Vector3Add(position, Forward());
    }

    void FPS_Camera::SetLooking(bool enable) {
        if (enable == looking) return;
        looking = enable;
        if (enable) {
            DisableCursor();
            skipNextMouseDelta = true;
        } else {
            EnableCursor();
        }
    }

    void FPS_Camera::Reset() {
        position = initialPosition;
        LookAt(initialPosition, initialTarget);
        ApplyToCamera();
    }

    void FPS_Camera::Update(float deltaTime) {
        SetLooking(IsMouseButtonDown(MOUSE_BUTTON_RIGHT));

        if (IsKeyPressed(keyMap.cameraResetPosition)) Reset();

        if (looking) {
            Vector2 delta = GetMouseDelta();
            if (skipNextMouseDelta) {
                skipNextMouseDelta = false;
            } else {
                yaw += delta.x * sensitivity;
                pitch -= delta.y * sensitivity;
                const float limit = 89.0f * DEG2RAD;
                pitch = Clamp(pitch, -limit, limit);
            }

            Vector3 forward = Forward();
            Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, { 0.0f, 1.0f, 0.0f }));
            Vector3 move = { 0.0f, 0.0f, 0.0f };

            if (IsKeyDown(keyMap.moveUp))    move = Vector3Add(move, forward);
            if (IsKeyDown(keyMap.moveDown))  move = Vector3Subtract(move, forward);
            if (IsKeyDown(keyMap.moveRight)) move = Vector3Add(move, right);
            if (IsKeyDown(keyMap.moveLeft))  move = Vector3Subtract(move, right);

            if (Vector3Length(move) > 0.0f) {
                move = Vector3Scale(Vector3Normalize(move), moveSpeed * deltaTime);
                position = Vector3Add(position, move);
            }
        }

        ApplyToCamera();
    }

    const Camera3D& FPS_Camera::GetCamera() const {
        return camera;
    }
}
