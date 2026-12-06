#pragma once
#include <raylib.h>
#include "game_world.h"

namespace Engine {

    // Шахова платформа з окремих StaticCube. Кожен куб - окремий об'єкт світу, тому
    // потрапляє у просторову сітку і відсікається окремо (раніше це був один об'єкт-контейнер).
    void CreatePlatform(GameWorld& world, int gridX, int gridZ, float cubeSize, Color color1, Color color2);

}
