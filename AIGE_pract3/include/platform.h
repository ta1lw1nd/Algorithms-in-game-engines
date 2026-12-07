#pragma once
#include <raylib.h>
#include "game_world.h"

namespace Engine {

    void CreatePlatform(GameWorld& world, int gridX, int gridZ, float cubeSize, Color color1, Color color2);

}
