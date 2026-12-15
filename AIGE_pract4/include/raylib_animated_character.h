#pragma once
#include "animated_character.h"

namespace Engine {

    class RaylibAnimatedCharacter : public AnimatedCharacter {
        protected:
            void ApplyPose() override;
    };
}
