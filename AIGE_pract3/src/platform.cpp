#include "platform.h"

namespace Engine {

    void CreatePlatform(GameWorld& world, int gridX, int gridZ, float cubeSize, Color color1, Color color2) {
        for (int i = 0; i < gridX; ++i) {
            for (int j = 0; j < gridZ; ++j) {
                world.Add<StaticCube>(
                    Vector3{ i * cubeSize - gridX * cubeSize / 2, 0.0f, j * cubeSize - gridZ * cubeSize / 2 },
                    Quaternion{ 0.0f, 0.0f, 0.0f, 1.0f },
                    Vector3{ cubeSize, cubeSize, cubeSize },
                    (i + j) % 2 == 0 ? color1 : color2);
            }
        }
    }

}
