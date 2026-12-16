#pragma once
#include <raylib.h>
#include <vector>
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
            void DrawSkeleton(Color color);

            void NextClip();
            void PreviousClip();
            void TogglePause();

            int GetClipIndex() const;
            int GetClipCount() const;
            float GetTime() const;
            bool IsPaused() const;
            const Model& GetModel() const;
            Vector3 PointToWorld(Vector3 modelPoint) const;

            // Test mode for the comparison: the chosen bone and its children are sampled
            // "seconds" late. rootBone < 0 delays the whole skeleton, seconds = 0 disables.
            void SetTestDelay(int rootBone, float seconds);
            const char* GetClipName() const;

        protected:
            virtual void ApplyPose();

            Model model;
            ModelAnimation* clips;
            int clipCount;
            int clipIndex;

            float time;
            float framesPerSecond;
            bool paused;
            bool loaded;

        private:
            void SampleClip();
            void BuildBoneMatrices();
            void SkinMeshes();

            Matrix ToMatrix(const ::Transform& bone) const;
            bool IsDelayed(int boneIndex) const;

            int delayRoot = -1;
            float delaySeconds = 0.0f;
    };
}
