#include "pose_comparison.h"
#include "raymath.h"
#include <cmath>

namespace Engine {

    namespace {
        const float historyLength = 0.5f;       // seconds
        const float positionThreshold = 0.01f;  // model units
        const float angleThreshold = 1.0f;      // degrees

        float AngleBetween(Quaternion a, Quaternion b) {
            a = QuaternionNormalize(a);
            b = QuaternionNormalize(b);
            float dot = fabsf(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
            // float noise near dot = 1 would otherwise look like a small angle
            if (dot > 0.999999f) return 0.0f;
            return 2.0f * acosf(dot) * RAD2DEG;
        }

        float MaxVertexDistance(const Model& a, const Model& b) {
            float result = 0.0f;
            for (int m = 0; m < a.meshCount && m < b.meshCount; m++) {
                const float* va = a.meshes[m].animVertices;
                const float* vb = b.meshes[m].animVertices;
                if (va == nullptr || vb == nullptr) continue;

                for (int v = 0; v < a.meshes[m].vertexCount; v++) {
                    Vector3 pa = { va[v * 3], va[v * 3 + 1], va[v * 3 + 2] };
                    Vector3 pb = { vb[v * 3], vb[v * 3 + 1], vb[v * 3 + 2] };
                    result = fmaxf(result, Vector3Distance(pa, pb));
                }
            }
            return result;
        }
    }

    void PoseComparison::Reset() {
        history.clear();
    }

    void PoseComparison::Update(const AnimatedCharacter& own, const AnimatedCharacter& reference, float deltaTime) {
        const Model& ownModel = own.GetModel();
        const Model& refModel = reference.GetModel();
        int count = ownModel.skeleton.boneCount;

        if (!own.IsPaused()) {
            clock += deltaTime;
            history.push_back({ clock, { refModel.currentPose, refModel.currentPose + count } });
            while (history.front().clock < clock - historyLength) history.pop_front();
        }

        bones.assign(count, BoneResult{});
        differingCount = 0;

        for (int i = 0; i < count; i++) {
            const ::Transform& pose = ownModel.currentPose[i];
            BoneResult& bone = bones[i];

            bone.positionError = Vector3Distance(pose.translation, refModel.currentPose[i].translation);
            bone.angleError = AngleBetween(pose.rotation, refModel.currentPose[i].rotation);
            bone.differs = bone.positionError > positionThreshold || bone.angleError > angleThreshold;
            if (!bone.differs) continue;
            differingCount++;

            // Lag: how long ago the reference bone was closest to where the own bone is now.
            float best = bone.positionError + bone.angleError * DEG2RAD;
            for (const Sample& sample : history) {
                float error = Vector3Distance(pose.translation, sample.pose[i].translation)
                            + AngleBetween(pose.rotation, sample.pose[i].rotation) * DEG2RAD;
                if (error < best) {
                    best = error;
                    bone.lag = clock - sample.clock;
                }
            }
        }

        maxVertexError = MaxVertexDistance(ownModel, refModel);
    }

    void PoseComparison::Draw(const AnimatedCharacter& own, const AnimatedCharacter& reference) const {
        const Model& ownModel = own.GetModel();
        const Model& refModel = reference.GetModel();

        for (int i = 0; i < (int)bones.size(); i++) {
            int parent = ownModel.skeleton.bones[i].parent;
            Vector3 joint = own.PointToWorld(ownModel.currentPose[i].translation);
            Color color = bones[i].differs ? RED : GREEN;

            DrawSphere(joint, bones[i].differs ? 0.06f : 0.03f, color);
            if (parent >= 0) {
                DrawCapsule(own.PointToWorld(ownModel.currentPose[parent].translation), joint,
                            0.02f, 8, 4, color);
            }

            if (!bones[i].differs) continue;

            // Ghost of the reference bone, drawn over the own skeleton.
            Vector3 target = own.PointToWorld(refModel.currentPose[i].translation);
            DrawSphereWires(target, 0.06f, 6, 8, BLUE);
            if (parent >= 0) {
                DrawCapsuleWires(own.PointToWorld(refModel.currentPose[parent].translation), target,
                                 0.02f, 6, 3, BLUE);
            }
            DrawLine3D(joint, target, MAROON);
        }
    }

    void PoseComparison::DrawPanel(const AnimatedCharacter& own, int x, int y) const {
        float maxPosition = 0.0f;
        float maxAngle = 0.0f;
        for (const BoneResult& bone : bones) {
            maxPosition = fmaxf(maxPosition, bone.positionError);
            maxAngle = fmaxf(maxAngle, bone.angleError);
        }

        DrawRectangle(x, y, 420, 320, Fade(BLACK, 0.75f));
        DrawText("Own vs raylib6", x + 10, y + 10, 20, RAYWHITE);
        DrawText(TextFormat("Differing bones: %d / %d", differingCount, (int)bones.size()),
                 x + 10, y + 40, 18, differingCount > 0 ? RED : GREEN);
        DrawText(TextFormat("Max position error: %.5f", maxPosition), x + 10, y + 62, 18, RAYWHITE);
        DrawText(TextFormat("Max rotation error: %.2f deg", maxAngle), x + 10, y + 84, 18, RAYWHITE);
        DrawText(TextFormat("Max vertex error: %.5f", maxVertexError), x + 10, y + 106, 18, RAYWHITE);

        int row = 0;
        for (int i = 0; i < (int)bones.size() && row < 8; i++) {
            if (!bones[i].differs) continue;
            DrawText(TextFormat("%s: lag %.0f ms, d = %.3f", own.GetModel().skeleton.bones[i].name,
                                bones[i].lag * 1000.0f, bones[i].positionError),
                     x + 10, y + 136 + row * 22, 18, ORANGE);
            row++;
        }
    }
}
