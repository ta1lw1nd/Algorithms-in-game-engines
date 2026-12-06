#include "spatial_hash_grid.h"
#include <algorithm>
#include <cmath>
#include "game_object.h"
#include "renderer.h"

namespace Engine {

    namespace {
        constexpr int COORD_LIMIT = (1 << 20) - 1;
        constexpr uint64_t COORD_MASK = (1ull << 21) - 1;

        uint64_t Pack(int x, int y, int z) {
            return (((uint64_t)(x + COORD_LIMIT)) & COORD_MASK)
                | ((((uint64_t)(y + COORD_LIMIT)) & COORD_MASK) << 21)
                | ((((uint64_t)(z + COORD_LIMIT)) & COORD_MASK) << 42);
        }

        int ClampCell(float v) {
            return (int)fmaxf(-(float)COORD_LIMIT, fminf((float)COORD_LIMIT, v));
        }

        bool Overlaps(const BoundingBox& a, const BoundingBox& b) {
            return a.min.x <= b.max.x && a.max.x >= b.min.x
                && a.min.y <= b.max.y && a.max.y >= b.min.y
                && a.min.z <= b.max.z && a.max.z >= b.min.z;
        }
    }

    SpatialHashGrid::SpatialHashGrid(float cellSize)
        : cellSize(cellSize > 0.0f ? cellSize : 1.0f), invCellSize(1.0f / (cellSize > 0.0f ? cellSize : 1.0f)) {}

    CellCoord SpatialHashGrid::ToCell(Vector3 p) const {
        return { ClampCell(floorf(p.x * invCellSize)), ClampCell(floorf(p.y * invCellSize)), ClampCell(floorf(p.z * invCellSize)) };
    }

    BoundingBox SpatialHashGrid::CellBox(const CellCoord& c) const {
        return { { c.x * cellSize, c.y * cellSize, c.z * cellSize },
                 { (c.x + 1) * cellSize, (c.y + 1) * cellSize, (c.z + 1) * cellSize } };
    }

    void SpatialHashGrid::AddToCells(GameObject* object) {
        SpatialProxy& p = object->Spatial();
        for (int x = p.min.x; x <= p.max.x; ++x)
            for (int y = p.min.y; y <= p.max.y; ++y)
                for (int z = p.min.z; z <= p.max.z; ++z) {
                    Cell& cell = cells[Pack(x, y, z)];
                    cell.coord = { x, y, z };
                    cell.objects.push_back(object);
                }
    }

    void SpatialHashGrid::RemoveFromCells(GameObject* object) {
        SpatialProxy& p = object->Spatial();
        for (int x = p.min.x; x <= p.max.x; ++x)
            for (int y = p.min.y; y <= p.max.y; ++y)
                for (int z = p.min.z; z <= p.max.z; ++z) {
                    auto it = cells.find(Pack(x, y, z));
                    if (it == cells.end()) continue;
                    std::vector<GameObject*>& objs = it->second.objects;
                    auto pos = std::find(objs.begin(), objs.end(), object);
                    if (pos != objs.end()) {
                        *pos = objs.back();
                        objs.pop_back();
                    }
                    if (objs.empty()) cells.erase(it);
                }
    }

    void SpatialHashGrid::Insert(GameObject* object) {
        SpatialProxy& p = object->Spatial();
        if (p.inGrid) return;
        p.box = object->GetBounds();
        p.min = ToCell(p.box.min);
        p.max = ToCell(p.box.max);
        AddToCells(object);
        p.inGrid = true;
        ++objectCount;
    }

    void SpatialHashGrid::Remove(GameObject* object) {
        SpatialProxy& p = object->Spatial();
        if (!p.inGrid) return;
        RemoveFromCells(object);
        p.inGrid = false;
        --objectCount;
    }

    void SpatialHashGrid::Update(GameObject* object) {
        SpatialProxy& p = object->Spatial();
        if (!p.inGrid) return;
        BoundingBox box = object->GetBounds();
        CellCoord mn = ToCell(box.min), mx = ToCell(box.max);
        if (mn == p.min && mx == p.max) {
            p.box = box;
            return;
        }
        RemoveFromCells(object);
        p.box = box;
        p.min = mn;
        p.max = mx;
        AddToCells(object);
    }

    void SpatialHashGrid::QueryAABB(const BoundingBox& box, std::vector<GameObject*>& out) {
        ++stamp;
        CellCoord mn = ToCell(box.min), mx = ToCell(box.max);
        auto visit = [&](const Cell& cell) {
            for (GameObject* object : cell.objects) {
                SpatialProxy& p = object->Spatial();
                if (p.queryStamp == stamp) continue;
                p.queryStamp = stamp;
                if (Overlaps(p.box, box)) out.push_back(object);
            }
        };
        long long range = (long long)(mx.x - mn.x + 1) * (mx.y - mn.y + 1) * (mx.z - mn.z + 1);
        if (range > (long long)cells.size()) {
            // запит більший, ніж кількість непорожніх комірок - дешевше пройтись по всіх
            for (const auto& entry : cells) {
                const CellCoord& c = entry.second.coord;
                if (c.x >= mn.x && c.x <= mx.x && c.y >= mn.y && c.y <= mx.y && c.z >= mn.z && c.z <= mx.z) visit(entry.second);
            }
        } else {
            for (int x = mn.x; x <= mx.x; ++x)
                for (int y = mn.y; y <= mx.y; ++y)
                    for (int z = mn.z; z <= mx.z; ++z) {
                        auto it = cells.find(Pack(x, y, z));
                        if (it != cells.end()) visit(it->second);
                    }
        }
    }

    void SpatialHashGrid::QueryFrustum(const Frustum& frustum, FrustumQueryResult& result) {
        ++stamp;
        result.cellsTotal = (int)cells.size();
        for (const auto& entry : cells) {
            const Cell& cell = entry.second;
            BoundingBox box = CellBox(cell.coord);
            FrustumTest test = frustum.Classify(box);
            if (test == FrustumTest::Outside) {
                result.culledCells.push_back({ box, (int)cell.objects.size() });
                continue;
            }
            for (GameObject* object : cell.objects) {
                SpatialProxy& p = object->Spatial();
                if (p.queryStamp == stamp) continue;
                p.queryStamp = stamp;
                if (test == FrustumTest::Inside || frustum.Intersects(p.box)) result.visible.push_back(object);
            }
        }
    }

    void SpatialHashGrid::QueryAll(std::vector<GameObject*>& out) {
        ++stamp;
        for (const auto& entry : cells) {
            for (GameObject* object : entry.second.objects) {
                SpatialProxy& p = object->Spatial();
                if (p.queryStamp == stamp) continue;
                p.queryStamp = stamp;
                out.push_back(object);
            }
        }
    }

    void SpatialHashGrid::Clear() {
        for (auto& entry : cells)
            for (GameObject* object : entry.second.objects) object->Spatial().inGrid = false;
        cells.clear();
        objectCount = 0;
    }

}
