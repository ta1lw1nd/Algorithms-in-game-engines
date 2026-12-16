#pragma once
#include <deque>
#include <vector>
#include "animated_character.h"

namespace Engine {

    // Compares the own animation player with the raylib one (the reference), bone by bone.
    class PoseComparison {
        public:
            void Reset();
            void Update(const AnimatedCharacter& own, const AnimatedCharacter& reference, float deltaTime);

            // Capsules of the own skeleton: green - matches, red - differs (blue - where it should be).
            void Draw(const AnimatedCharacter& own, const AnimatedCharacter& reference) const;
            void DrawPanel(const AnimatedCharacter& own, int x, int y) const;

        private:
            struct Sample {
                float clock;
                std::vector<::Transform> pose;
            };

            struct BoneResult {
                float positionError = 0.0f;  // model units
                float angleError = 0.0f;     // degrees
                float lag = 0.0f;            // seconds
                bool differs = false;
            };

            std::deque<Sample> history;      // recent reference poses
            std::vector<BoneResult> bones;
            float clock = 0.0f;
            float maxVertexError = 0.0f;
            int differingCount = 0;
    };
}
