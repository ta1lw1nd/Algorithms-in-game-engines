#pragma once
#include <raylib.h>
#include "game_object.h"

namespace Engine {

    // Ігровий об'єкт із фізичним тілом (куля, кеглі, статичні колайдери). Відображається моделлю,
    // створеною через GenMeshCube / GenMeshSphere + LoadModelFromMesh, і малюється DrawModelEx
    // з поворотом, який приходить із фізики.
    class PhysicsProp : public GameObject {
        private:
            Model* model;
            Color color;
            bool visible;
        public:
            // Модель має бути одиничного розміру: куб 1x1x1 або сфера діаметром 1.
            PhysicsProp(Model* model, Vector3 position, Quaternion rotation, const PhysicsBodyDesc& desc, Color color, bool visible = true);

            bool IsDynamic() const override { return !physicsDesc->IsStatic(); }
            BoundingBox GetBounds() const override;     // AABB з урахуванням повороту
            void Draw() override;
    };

}
