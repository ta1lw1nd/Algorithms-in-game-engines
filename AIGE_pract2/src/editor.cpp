#include "editor.h"
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <input.h>

namespace Engine {

    namespace {
        constexpr float GROUND_TOP = 0.5f;

        struct Preset {
            EditorObjectType type;
            const char* id;
            const char* label;
            Vector3 scale;
            Color color;
        };

        const Preset PRESETS[] = {
            { EditorObjectType::Cube1,       "cube1",  "1 - Cube 1x1x1",       { 1.0f, 1.0f, 1.0f },   ORANGE },
            { EditorObjectType::Cube10,      "cube10", "2 - Cube 10x10x1",     { 10.0f, 10.0f, 1.0f }, BROWN },
            { EditorObjectType::PlayerSpawn, "player", "3 - Player spawn",     { 1.0f, 2.0f, 1.0f },   GREEN },
            { EditorObjectType::CameraSpawn, "camera", "4 - Camera point",     { 1.0f, 1.0f, 1.0f },   SKYBLUE },
        };

        const Preset& GetPreset(EditorObjectType type) {
            for (const Preset& p : PRESETS) if (p.type == type) return p;
            return PRESETS[0];
        }
    }

    LevelEditor::LevelEditor(GameWorld& world, GameCamera& camera, LogManager& eventLog, const char* mapPath)
        : world(world), camera(camera), eventLog(eventLog), mapPath(mapPath), enabled(false),
          current(EditorObjectType::Cube1), playerSpawn(nullptr), cameraSpawn(nullptr),
          hasPreview(false), previewPosition({ 0.0f, 0.0f, 0.0f }), hovered(nullptr) {}

    BoundingBox LevelEditor::BoxOf(const GameObject* object) const {
        Vector3 p = object->GetPosition();
        Vector3 s = object->GetScale();
        return { { p.x - s.x / 2, p.y - s.y / 2, p.z - s.z / 2 }, { p.x + s.x / 2, p.y + s.y / 2, p.z + s.z / 2 } };
    }


    bool LevelEditor::ComputePlacement(const Ray& ray, Vector3 size, Vector3& outPosition) const {
        float bestDistance = FLT_MAX;
        float point[3] = {}, normal[3] = {};
        bool hit = false;

        if (ray.direction.y < -1e-6f) {
            float t = (GROUND_TOP - ray.position.y) / ray.direction.y;
            if (t > 0.0f) {
                bestDistance = t;
                point[0] = ray.position.x + ray.direction.x * t;
                point[1] = GROUND_TOP;
                point[2] = ray.position.z + ray.direction.z * t;
                normal[0] = 0.0f; normal[1] = 1.0f; normal[2] = 0.0f;
                hit = true;
            }
        }

        for (const GameObject* object : placed) {
            RayCollision c = GetRayCollisionBox(ray, BoxOf(object));
            if (c.hit && c.distance < bestDistance) {
                bestDistance = c.distance;
                point[0] = c.point.x; point[1] = c.point.y; point[2] = c.point.z;
                normal[0] = c.normal.x; normal[1] = c.normal.y; normal[2] = c.normal.z;
                hit = true;
            }
        }
        if (!hit) return false;

        float s[3] = { size.x, size.y, size.z };
        float out[3];
        for (int a = 0; a < 3; ++a) {
            if (fabsf(normal[a]) > 0.5f) out[a] = point[a] + normal[a] * s[a] / 2.0f;  // по нормалі - впритул до грані
            else out[a] = roundf(point[a]);                                            // вздовж грані - сітка 1x1
        }
        outPosition = { out[0], out[1], out[2] };
        return true;
    }

    GameObject* LevelEditor::PickObject(const Ray& ray) const {
        GameObject* best = nullptr;
        float bestDistance = FLT_MAX;
        for (GameObject* object : placed) {
            RayCollision c = GetRayCollisionBox(ray, BoxOf(object));
            if (c.hit && c.distance < bestDistance) {
                bestDistance = c.distance;
                best = object;
            }
        }
        return best;
    }

    GameObject* LevelEditor::Place(EditorObjectType type, Vector3 position) {
        if (type == EditorObjectType::PlayerSpawn && playerSpawn) Remove(playerSpawn);
        if (type == EditorObjectType::CameraSpawn && cameraSpawn) Remove(cameraSpawn);

        const Preset& preset = GetPreset(type);
        GameObject* object = nullptr;
        if (type == EditorObjectType::Cube1 || type == EditorObjectType::Cube10) {
            object = &world.Add<StaticCube>(position, Quaternion{ 0.0f, 0.0f, 0.0f, 1.0f }, preset.scale, preset.color);
        } else {
            object = &world.Add<SpawnMarker>(position, preset.scale, preset.color);
        }
        object->SetEditorType(type);
        placed.push_back(object);

        if (type == EditorObjectType::PlayerSpawn) {
            playerSpawn = object;
            camera.SetLookTarget(position);
        } else if (type == EditorObjectType::CameraSpawn) {
            cameraSpawn = object;
            camera.SetPosition(position);
        }
        return object;
    }

    void LevelEditor::Remove(GameObject* object) {
        for (size_t i = 0; i < placed.size(); ++i) {
            if (placed[i] == object) { placed.erase(placed.begin() + i); break; }
        }
        if (object == playerSpawn) { playerSpawn = nullptr; camera.ClearLookTarget(); }
        if (object == cameraSpawn) cameraSpawn = nullptr;
        if (object == hovered) hovered = nullptr;
        world.Remove(object);
    }

    void LevelEditor::ClearAll() {
        while (!placed.empty()) Remove(placed.back());
    }

    void LevelEditor::Update() {
        if (IsKeyPressed(keyMap.editorModeToggle)) {
            enabled = !enabled;
            eventLog.AddLog(std::string("Editor mode: ") + (enabled ? "ON" : "OFF"));
        }
        if (IsKeyPressed(keyMap.saveMap)) Save();
        if (IsKeyPressed(keyMap.loadMap)) Load();

        hasPreview = false;
        hovered = nullptr;
        if (!enabled) return;

        if (IsKeyPressed(keyMap.placeCube1)) current = EditorObjectType::Cube1;
        if (IsKeyPressed(keyMap.placeCube10)) current = EditorObjectType::Cube10;
        if (IsKeyPressed(keyMap.placePlayerSpawn)) current = EditorObjectType::PlayerSpawn;
        if (IsKeyPressed(keyMap.placeCameraSpawn)) current = EditorObjectType::CameraSpawn;

        Ray ray = GetScreenToWorldRay(GetMousePosition(), camera.GetCamera());
        hasPreview = ComputePlacement(ray, GetPreset(current).scale, previewPosition);
        hovered = PickObject(ray);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hasPreview) {
            Place(current, previewPosition);
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && hovered) {
            Remove(hovered);
            hovered = nullptr;
        }
    }

    void LevelEditor::Draw3D() {
        if (!enabled) return;
        if (hasPreview) {
            Vector3 s = GetPreset(current).scale;
            DrawCubeWires(previewPosition, s.x, s.y, s.z, GetPreset(current).color);
        }
        if (hovered) {
            Vector3 p = hovered->GetPosition(), s = hovered->GetScale();
            DrawCubeWires(p, s.x + 0.1f, s.y + 0.1f, s.z + 0.1f, RED);
        }
    }

    void LevelEditor::DrawUI() {
        if (!enabled) return;
        int y = GetScreenHeight() - 130;
        DrawRectangle(10, y - 10, 430, 125, Fade(BLACK, 0.6f));
        DrawText("EDITOR MODE (F1 to exit)", 20, y, 20, YELLOW);
        DrawText(TextFormat("Selected: %s", GetPreset(current).label), 20, y + 25, 18, GetPreset(current).color);
        DrawText("1/2/3/4 - select object", 20, y + 50, 16, WHITE);
        DrawText("LMB - add   RMB - remove", 20, y + 70, 16, WHITE);
        DrawText(TextFormat("F2 - save   F3 - load   (%s)", mapPath.c_str()), 20, y + 90, 16, WHITE);
    }

    bool LevelEditor::Save() {
        std::ofstream file(mapPath);
        if (!file) {
            eventLog.AddLog("Save FAILED: cannot open " + mapPath);
            return false;
        }
        file << "# AIGE level map v1\n# type x y z\n";
        for (const GameObject* object : placed) {
            Vector3 p = object->GetPosition();
            char line[160];
            snprintf(line, sizeof(line), "%s %.4f %.4f %.4f\n", GetPreset(object->GetEditorType()).id, p.x, p.y, p.z);
            file << line;
        }
        eventLog.AddLog("Saved " + std::to_string(placed.size()) + " objects to " + mapPath);
        return true;
    }

    bool LevelEditor::Load() {
        std::ifstream file(mapPath);
        if (!file) {
            eventLog.AddLog("Load FAILED: cannot open " + mapPath);
            return false;
        }
        ClearAll();
        std::string line;
        int loaded = 0, skipped = 0;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream in(line);
            std::string id;
            Vector3 p;
            if (!(in >> id >> p.x >> p.y >> p.z)) { ++skipped; continue; }
            bool known = false;
            for (const Preset& preset : PRESETS) {
                if (id == preset.id) { Place(preset.type, p); known = true; ++loaded; break; }
            }
            if (!known) ++skipped;
        }
        std::string msg = "Loaded " + std::to_string(loaded) + " objects from " + mapPath;
        if (skipped > 0) msg += " (" + std::to_string(skipped) + " bad lines skipped)";
        eventLog.AddLog(msg);
        return true;
    }

}
