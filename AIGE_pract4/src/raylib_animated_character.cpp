#include "raylib_animated_character.h"

namespace Engine {

    void RaylibAnimatedCharacter::ApplyPose() {
        UpdateModelAnimation(model, clips[clipIndex], time * framesPerSecond);
    }
}
