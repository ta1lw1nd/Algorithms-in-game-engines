#pragma once
#include "raylib.h"

struct KeyBindings{
    KeyboardKey debugLogToggle;
    KeyboardKey debugScopeMarkerToggle;
    KeyboardKey editorModeToggle;
    KeyboardKey saveMap;
    KeyboardKey loadMap;
    KeyboardKey fullscreenToggle;
    KeyboardKey cameraResetPosition;
    KeyboardKey moveLeft;
    KeyboardKey moveRight;
    KeyboardKey moveUp;
    KeyboardKey moveDown;
    KeyboardKey jump;
};

extern KeyBindings keyMap;
