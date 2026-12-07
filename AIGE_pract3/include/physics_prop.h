#pragma once
#include <raylib.h>
#include "game_object.h"

namespace Engine {



    class PhysicsProp : public GameObject {
        private:
            Model* model;
            Color color;
            bool visible;
        public:

            PhysicsProp(Model* model, Vector3 position, Quaternion rotation, const PhysicsBodyDesc& desc, Color color, bool visible = true);

            bool IsDynamic() const override { return !physicsDesc->IsStatic(); }
            BoundingBox GetBounds() const override;
            void Draw() override;
    };

}
