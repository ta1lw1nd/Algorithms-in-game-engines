#pragma once
#include <raylib.h>
#include <vector>

namespace Engine {

    struct Plane {
        Vector3 normal = { 0.0f, 0.0f, 0.0f };
        float d = 0.0f;
    };

    enum class FrustumTest { Outside, Intersect, Inside };

    class Frustum {
        private:
            Plane planes[6];
        public:
            void Build(const Camera3D& camera, float aspect);
            bool Intersects(const BoundingBox& box) const;
            FrustumTest Classify(const BoundingBox& box) const;
    };

    struct RenderStats {
        int visible = 0;
        int culled = 0;
        int cells = 0;          // непорожні комірки просторової сітки
        int culledCells = 0;    // комірки, відкинуті цілком
        int Total() const { return visible + culled; }
    };

    struct DebugItem {
        float x, z, size;
        bool visible;
    };

    class Renderer {
        private:
            Frustum frustum;
            Camera3D camera{};
            bool cullingEnabled = true;
            bool debugEnabled = true;
            RenderStats stats;
            std::vector<DebugItem> items;
        public:
            void BeginFrame(const Camera3D& camera);
            const Frustum& GetFrustum() const { return frustum; }
            // Статистику і дебаг-елементи заповнює GameWorld::Draw після запиту до просторової сітки.
            void SetStats(int visible, int culled, int cells, int culledCells);
            void AddDebugItem(const BoundingBox& box, bool visible);

            void ToggleCulling() { cullingEnabled = !cullingEnabled; }
            void ToggleDebug() { debugEnabled = !debugEnabled; }
            bool IsCullingEnabled() const { return cullingEnabled; }
            bool IsDebugEnabled() const { return debugEnabled; }
            const RenderStats& GetStats() const { return stats; }

            void DrawDebug(float rightX, float bottomY);
    };

}
