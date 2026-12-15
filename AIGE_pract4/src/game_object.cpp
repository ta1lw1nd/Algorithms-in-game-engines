#include "game_object.h"

namespace Engine {

    GameObject::~GameObject() = default;

    void GameObject::Draw() {}
    void GameObject::Update(float deltaTime) {}

    Vector3 GameObject::GetPosition() const { return transform.position; }
    void GameObject::SetPosition(const Vector3& position) { transform.position = position; }

    Quaternion GameObject::GetRotation() const { return transform.rotation; }
    void GameObject::SetRotation(const Quaternion& rotation) { transform.rotation = rotation; }

    Vector3 GameObject::GetScale() const { return transform.scale; }
    void GameObject::SetScale(const Vector3& scale) { transform.scale = scale; }
}
