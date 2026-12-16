#include "animated_character.h"
#include "raymath.h"
#include <cmath>

namespace Engine {

    AnimatedCharacter::AnimatedCharacter()
        : model{}, clips(nullptr), clipCount(0), clipIndex(0),
          time(0.0f), framesPerSecond(30.0f), paused(false), loaded(false) {
    }

    AnimatedCharacter::~AnimatedCharacter() {
        Unload();
    }

    bool AnimatedCharacter::Load(const char* modelPath, const char* animationPath) {
        model = LoadModel(modelPath);
        if (model.meshCount == 0 || model.skeleton.boneCount == 0) {
            TraceLog(LOG_WARNING, "AnimatedCharacter: model has no meshes or no skeleton");
            return false;
        }
        loaded = true;

        clips = LoadModelAnimations(animationPath, &clipCount);
        if (clips == nullptr || clipCount == 0) {
            TraceLog(LOG_WARNING, "AnimatedCharacter: no animations found");
            return false;
        }

        if (!IsModelAnimationValid(model, clips[0])) {
            TraceLog(LOG_WARNING, "AnimatedCharacter: animation bones do not match model skeleton");
            return false;
        }

        clipIndex = 0;
        time = 0.0f;
        ApplyPose();
        return true;
    }

    void AnimatedCharacter::Unload() {
        if (clips != nullptr) {
            UnloadModelAnimations(clips, clipCount);
            clips = nullptr;
            clipCount = 0;
        }
        if (loaded) {
            UnloadModel(model);
            loaded = false;
        }
    }

    void AnimatedCharacter::Update(float deltaTime) {
        if (!loaded || clips == nullptr || paused) return;

        time += deltaTime;

        float duration = clips[clipIndex].keyframeCount / framesPerSecond;
        while (time >= duration) time -= duration;

        ApplyPose();
    }

    void AnimatedCharacter::ApplyPose() {
        SampleClip();
        BuildBoneMatrices();
        SkinMeshes();
    }

    void AnimatedCharacter::SampleClip() {
        ModelAnimation& clip = clips[clipIndex];

        float duration = clip.keyframeCount / framesPerSecond;

        for (int i = 0; i < model.skeleton.boneCount; i++) {
            float boneTime = time;
            if (IsDelayed(i)) {
                boneTime = fmodf(time - delaySeconds, duration);
                if (boneTime < 0.0f) boneTime += duration;
            }

            float frame = boneTime * framesPerSecond;
            int frameA = (int)frame % clip.keyframeCount;
            int frameB = (frameA + 1) % clip.keyframeCount;
            float blend = frame - (int)frame;

            ::Transform a = clip.keyframePoses[frameA][i];
            ::Transform b = clip.keyframePoses[frameB][i];

            model.currentPose[i].translation = Vector3Lerp(a.translation, b.translation, blend);
            model.currentPose[i].rotation = QuaternionSlerp(a.rotation, b.rotation, blend);
            model.currentPose[i].scale = Vector3Lerp(a.scale, b.scale, blend);
        }
    }

    void AnimatedCharacter::BuildBoneMatrices() {
        for (int i = 0; i < model.skeleton.boneCount; i++) {
            Matrix bind = ToMatrix(model.skeleton.bindPose[i]);
            Matrix current = ToMatrix(model.currentPose[i]);
            model.boneMatrices[i] = MatrixMultiply(MatrixInvert(bind), current);
        }
    }

    void AnimatedCharacter::SkinMeshes() {
        for (int m = 0; m < model.meshCount; m++) {
            Mesh& mesh = model.meshes[m];
            if (mesh.boneWeights == nullptr || mesh.boneIndices == nullptr) continue;

            if (mesh.animVertices == nullptr) {
                mesh.animVertices = (float*)MemAlloc(mesh.vertexCount * 3 * sizeof(float));
            }

            for (int v = 0; v < mesh.vertexCount; v++) {
                Vector3 original = { mesh.vertices[v * 3], mesh.vertices[v * 3 + 1], mesh.vertices[v * 3 + 2] };
                Vector3 result = { 0.0f, 0.0f, 0.0f };

                for (int j = 0; j < 4; j++) {
                    float weight = mesh.boneWeights[v * 4 + j];
                    if (weight == 0.0f) continue;

                    int boneIndex = mesh.boneIndices[v * 4 + j];
                    Vector3 moved = Vector3Transform(original, model.boneMatrices[boneIndex]);
                    result = Vector3Add(result, Vector3Scale(moved, weight));
                }

                mesh.animVertices[v * 3] = result.x;
                mesh.animVertices[v * 3 + 1] = result.y;
                mesh.animVertices[v * 3 + 2] = result.z;
            }

            UpdateMeshBuffer(mesh, 0, mesh.animVertices, mesh.vertexCount * 3 * sizeof(float), 0);
        }
    }

    void AnimatedCharacter::Draw() {
        if (!loaded) return;

        Vector3 axis = { 0.0f, 1.0f, 0.0f };
        float angle = 0.0f;
        QuaternionToAxisAngle(transform.rotation, &axis, &angle);

        DrawModelEx(model, transform.position, axis, angle * RAD2DEG, transform.scale, WHITE);
    }

    void AnimatedCharacter::DrawSkeleton(Color color) {
        if (!loaded) return;

        for (int i = 0; i < model.skeleton.boneCount; i++) {
            int parent = model.skeleton.bones[i].parent;
            if (parent < 0) continue;

            DrawCapsule(PointToWorld(model.currentPose[parent].translation),
                        PointToWorld(model.currentPose[i].translation), 0.02f, 8, 4, color);
        }
    }

    void AnimatedCharacter::NextClip() {
        if (!loaded || clipCount == 0) return;

        clipIndex = (clipIndex + 1) % clipCount;
        time = 0.0f;
        ApplyPose();
    }

    void AnimatedCharacter::PreviousClip() {
        if (!loaded || clipCount == 0) return;

        clipIndex = (clipIndex - 1 + clipCount) % clipCount;
        time = 0.0f;
        ApplyPose();
    }

    void AnimatedCharacter::TogglePause() {
        paused = !paused;
    }

    int AnimatedCharacter::GetClipIndex() const {
        return clipIndex;
    }

    int AnimatedCharacter::GetClipCount() const {
        return clipCount;
    }

    const char* AnimatedCharacter::GetClipName() const {
        if (clips == nullptr) return "none";
        return clips[clipIndex].name;
    }

    Matrix AnimatedCharacter::ToMatrix(const ::Transform& bone) const {
        Matrix scale = MatrixScale(bone.scale.x, bone.scale.y, bone.scale.z);
        Matrix rotation = QuaternionToMatrix(bone.rotation);
        Matrix translation = MatrixTranslate(bone.translation.x, bone.translation.y, bone.translation.z);
        return MatrixMultiply(MatrixMultiply(scale, rotation), translation);
    }

    Vector3 AnimatedCharacter::PointToWorld(Vector3 modelPoint) const {
        Vector3 point = Vector3Multiply(modelPoint, transform.scale);
        point = Vector3RotateByQuaternion(point, transform.rotation);
        return Vector3Add(point, transform.position);
    }

    bool AnimatedCharacter::IsDelayed(int boneIndex) const {
        if (delaySeconds <= 0.0f) return false;
        if (delayRoot < 0) return true;

        for (int i = boneIndex; i >= 0; i = model.skeleton.bones[i].parent) {
            if (i == delayRoot) return true;
        }
        return false;
    }

    void AnimatedCharacter::SetTestDelay(int rootBone, float seconds) {
        delayRoot = rootBone;
        delaySeconds = seconds;
        if (loaded && clips != nullptr) ApplyPose();
    }

    float AnimatedCharacter::GetTime() const { return time; }
    bool AnimatedCharacter::IsPaused() const { return paused; }
    const Model& AnimatedCharacter::GetModel() const { return model; }
}
