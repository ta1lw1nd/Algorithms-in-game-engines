#include "game_object.h"
#include "game_world.h"

namespace Engine {

    BoundingBox GameObject::GetBounds() const {
        Vector3 p = transform.position, s = transform.scale;
        return { { p.x - s.x / 2, p.y - s.y / 2, p.z - s.z / 2 }, { p.x + s.x / 2, p.y + s.y / 2, p.z + s.z / 2 } };
    }

    void GameObject::SetActive(bool value) {
        if (active == value) return;
        active = value;
        if (world) world->OnActiveChanged(this);
    }

    StaticCube::StaticCube(Vector3 position, Quaternion rotation, Vector3 scale, Color color) {
        transform.position = position;
        transform.rotation = rotation;
        transform.scale = scale;
        this->color = color;
    }

    void StaticCube::Draw() {
        DrawCube(transform.position, transform.scale.x, transform.scale.y, transform.scale.z, color);
    }

    SpawnMarker::SpawnMarker(Vector3 position, Vector3 scale, Color color) : color(color) {
        transform.position = position;
        transform.scale = scale;
    }

    void SpawnMarker::Draw() {
        DrawCube(transform.position, transform.scale.x, transform.scale.y, transform.scale.z, Fade(color, 0.6f));
        DrawCubeWires(transform.position, transform.scale.x, transform.scale.y, transform.scale.z, color);
    }

    Target::Target(Vector3 position, Quaternion rotation, Vector3 scale) {
        transform.position = position;
        transform.rotation = rotation;
        transform.scale = scale;
    }

    void Target::Draw() {
        DrawCube(transform.position, transform.scale.x, transform.scale.y, transform.scale.z, WHITE);
    }

}
