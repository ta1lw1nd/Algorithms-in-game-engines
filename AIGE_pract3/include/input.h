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
    KeyboardKey cullingToggle;
    KeyboardKey rendererDebugToggle;
    KeyboardKey placeCube1;
    KeyboardKey placeCube10;
    KeyboardKey placePlayerSpawn;
    KeyboardKey placeCameraSpawn;
    KeyboardKey shootBall;
    KeyboardKey sceneSmall;
    KeyboardKey sceneLarge;
    KeyboardKey sceneReset;
};

extern KeyBindings keyMap;
