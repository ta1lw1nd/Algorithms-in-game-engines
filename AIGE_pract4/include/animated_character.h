#pragma once
#include <raylib.h>
#include "game_object.h"

namespace Engine {

    class AnimatedCharacter : public GameObject {
        public:
            AnimatedCharacter();
            ~AnimatedCharacter();

            bool Load(const char* modelPath, const char* animationPath);
            void Unload();

            void Update(float deltaTime) override;
            void Draw() override;
            void DrawSkeleton();

            void NextClip();
            void PreviousClip();
            void TogglePause();

            int GetClipIndex() const;
            int GetClipCount() const;
            const char* GetClipName() const;

        private:
            void ApplyPose();
            void SampleClip();
            void BuildBoneMatrices();
            void SkinMeshes();

            Matrix ToMatrix(const ::Transform& bone) const;
            Vector3 BoneToWorld(int boneIndex) const;

            Model model;
            ModelAnimation* clips;
            int clipCount;
            int clipIndex;

            float time;
            float framesPerSecond;
            bool paused;
            bool loaded;
    };
}
