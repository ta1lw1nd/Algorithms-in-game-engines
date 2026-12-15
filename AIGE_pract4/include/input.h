#pragma once
#include "raylib.h"

struct KeyBindings{
    KeyboardKey fullscreenToggle;
    KeyboardKey cameraResetPosition;
    KeyboardKey moveLeft;
    KeyboardKey moveRight;
    KeyboardKey moveUp;
    KeyboardKey moveDown;
    KeyboardKey jump;
    KeyboardKey animationPauseToggle;
    KeyboardKey animationNextClip;
    KeyboardKey animationPreviousClip;
    KeyboardKey skeletonDrawToggle;
};

extern KeyBindings keyMap;
