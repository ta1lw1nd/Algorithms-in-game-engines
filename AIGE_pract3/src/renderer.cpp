#include "renderer.h"
#include <cmath>
#include <raymath.h>
#include <rlgl.h>

namespace Engine {

    namespace {
        Plane MakePlane(float a, float b, float c, float d) {
            float len = sqrtf(a * a + b * b + c * c);
            return { { a / len, b / len, c / len }, d / len };
        }
    }

    void Frustum::Build(const Camera3D& camera, float aspect) {
        Matrix view = MatrixLookAt(camera.position, camera.target, camera.up);
        Matrix proj = MatrixPerspective(camera.fovy * DEG2RAD, aspect, rlGetCullDistanceNear(), rlGetCullDistanceFar());
        Matrix m = MatrixMultiply(view, proj);

        float x[4] = { m.m0, m.m4, m.m8,  m.m12 };
        float y[4] = { m.m1, m.m5, m.m9,  m.m13 };
        float z[4] = { m.m2, m.m6, m.m10, m.m14 };
        float w[4] = { m.m3, m.m7, m.m11, m.m15 };

        planes[0] = MakePlane(w[0] + x[0], w[1] + x[1], w[2] + x[2], w[3] + x[3]);  // left
        planes[1] = MakePlane(w[0] - x[0], w[1] - x[1], w[2] - x[2], w[3] - x[3]);  // right
        planes[2] = MakePlane(w[0] + y[0], w[1] + y[1], w[2] + y[2], w[3] + y[3]);  // bottom
        planes[3] = MakePlane(w[0] - y[0], w[1] - y[1], w[2] - y[2], w[3] - y[3]);  // top
        planes[4] = MakePlane(w[0] + z[0], w[1] + z[1], w[2] + z[2], w[3] + z[3]);  // near
        planes[5] = MakePlane(w[0] - z[0], w[1] - z[1], w[2] - z[2], w[3] - z[3]);  // far
    }

    bool Frustum::Intersects(const BoundingBox& box) const {
        for (const Plane& p : planes) {
            Vector3 v = {
                p.normal.x >= 0.0f ? box.max.x : box.min.x,
                p.normal.y >= 0.0f ? box.max.y : box.min.y,
                p.normal.z >= 0.0f ? box.max.z : box.min.z
            };
            if (p.normal.x * v.x + p.normal.y * v.y + p.normal.z * v.z + p.d < 0.0f) return false;
        }
        return true;
    }

    FrustumTest Frustum::Classify(const BoundingBox& box) const {
        bool intersect = false;
        for (const Plane& p : planes) {
            Vector3 pv = {
                p.normal.x >= 0.0f ? box.max.x : box.min.x,
                p.normal.y >= 0.0f ? box.max.y : box.min.y,
                p.normal.z >= 0.0f ? box.max.z : box.min.z
            };
            if (p.normal.x * pv.x + p.normal.y * pv.y + p.normal.z * pv.z + p.d < 0.0f) return FrustumTest::Outside;
            Vector3 nv = {
                p.normal.x >= 0.0f ? box.min.x : box.max.x,
                p.normal.y >= 0.0f ? box.min.y : box.max.y,
                p.normal.z >= 0.0f ? box.min.z : box.max.z
            };
            if (p.normal.x * nv.x + p.normal.y * nv.y + p.normal.z * nv.z + p.d < 0.0f) intersect = true;
        }
        return intersect ? FrustumTest::Intersect : FrustumTest::Inside;
    }

    void Renderer::BeginFrame(const Camera3D& cam) {
        camera = cam;
        float aspect = (float)GetScreenWidth() / (float)GetScreenHeight();
        frustum.Build(camera, aspect);
        stats = RenderStats{};
        items.clear();
    }

    void Renderer::SetStats(int visible, int culled, int cells, int culledCells) {
        stats.visible = visible;
        stats.culled = culled;
        stats.cells = cells;
        stats.culledCells = culledCells;
    }

    void Renderer::AddDebugItem(const BoundingBox& box, bool visible) {
        items.push_back({ (box.min.x + box.max.x) * 0.5f, (box.min.z + box.max.z) * 0.5f, fmaxf(box.max.x - box.min.x, box.max.z - box.min.z), visible });
    }

    void Renderer::DrawDebug(float rightX, float bottomY) {
        if (!debugEnabled) return;

        const int mapSize = 220;
        const float worldRange = 60.0f;
        const int panelW = mapSize + 20;
        const int panelH = 120 + mapSize + 30;
        const int x0 = (int)rightX - panelW;
        const int y0 = (int)bottomY - panelH;
        const int mapX = x0 + 10;
        const int mapY = y0 + 120;

        DrawRectangle(x0, y0, panelW, panelH, Fade(BLACK, 0.65f));
        DrawText("RENDERER DEBUG (F7)", x0 + 10, y0 + 8, 18, YELLOW);
        DrawText(cullingEnabled ? "Frustum culling: ON  (F6)" : "Frustum culling: OFF (F6)", x0 + 10, y0 + 30, 16, cullingEnabled ? GREEN : RED);

        int total = stats.Total();
        float visiblePct = total > 0 ? 100.0f * stats.visible / total : 0.0f;
        DrawText(TextFormat("Visible: %d (%.1f%%)", stats.visible, visiblePct), x0 + 10, y0 + 52, 16, GREEN);
        DrawText(TextFormat("Culled:  %d (%.1f%%)", stats.culled, 100.0f - visiblePct), x0 + 10, y0 + 70, 16, RED);
        DrawText(TextFormat("Total:   %d  cells: %d/%d culled", total, stats.cells, stats.culledCells), x0 + 10, y0 + 88, 16, WHITE);

        int barW = panelW - 20;
        int visW = total > 0 ? (int)(barW * (float)stats.visible / total) : 0;
        DrawRectangle(x0 + 10, y0 + 108, barW, 6, Fade(RED, 0.8f));
        DrawRectangle(x0 + 10, y0 + 108, visW, 6, GREEN);

        DrawRectangle(mapX, mapY, mapSize, mapSize, Fade(DARKGRAY, 0.5f));
        const float scale = mapSize / (2.0f * worldRange);
        auto toMapX = [&](float x) { return mapX + (x + worldRange) * scale; };
        auto toMapY = [&](float z) { return mapY + (z + worldRange) * scale; };

        BeginScissorMode(mapX, mapY, mapSize, mapSize);
        for (const DebugItem& item : items) {
            float s = fmaxf(2.0f, item.size * scale * 0.5);
            DrawRectangleV({ toMapX(item.x) - s * 0.5f, toMapY(item.z) - s * 0.5f }, { s, s }, item.visible ? Fade(GREEN, 0.3f) : Fade(RED, 0.3f));
        }

        const float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
        Vector2 corners[4] = { { 0, 0 }, { w, 0 }, { w, h }, { 0, h } };
        Vector2 pts[4];
        for (int i = 0; i < 4; ++i) {
            Ray ray = GetScreenToWorldRay(corners[i], camera);
            float horizontal = sqrtf(ray.direction.x * ray.direction.x + ray.direction.z * ray.direction.z);
            float t = horizontal > 1e-6f ? 400.0f / horizontal : 400.0f;
            if (ray.direction.y < -1e-4f) t = fminf(t, (0.5f - ray.position.y) / ray.direction.y);
            pts[i] = { toMapX(ray.position.x + ray.direction.x * t), toMapY(ray.position.z + ray.direction.z * t) };
        }
        for (int i = 0; i < 4; ++i) DrawLineEx(pts[i], pts[(i + 1) % 4], 2.0f, YELLOW);
        DrawCircleV({ toMapX(camera.position.x), toMapY(camera.position.z) }, 4.0f, WHITE);
        EndScissorMode();

        DrawRectangleLines(mapX, mapY, mapSize, mapSize, GRAY);
        DrawText("green - visible, red - culled, yellow - view", mapX, mapY + mapSize + 6, 12, LIGHTGRAY);
    }

}
