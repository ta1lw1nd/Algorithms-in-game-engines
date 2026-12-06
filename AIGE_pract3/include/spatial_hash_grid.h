#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include <raylib.h>

namespace Engine {

    class GameObject;
    class Frustum;

    struct CellCoord {
        int x = 0, y = 0, z = 0;
        bool operator==(const CellCoord& o) const { return x == o.x && y == o.y && z == o.z; }
    };

    // Служебні дані, які сітка зберігає всередині GameObject (щоб не мати окремої map<object, ...>).
    struct SpatialProxy {
        BoundingBox box{};          // AABB на момент останнього Insert/Update
        CellCoord min{}, max{};     // діапазон комірок, які покриває об'єкт
        uint32_t queryStamp = 0;    // дедуплікація об'єктів, що лежать у кількох комірках
        bool inGrid = false;
    };

    struct CulledCell {
        BoundingBox box;
        int objects;
    };

    struct FrustumQueryResult {
        std::vector<GameObject*> visible;
        std::vector<CulledCell> culledCells;    // лише для дебагу
        int cellsTotal = 0;
        void Clear() { visible.clear(); culledCells.clear(); cellsTotal = 0; }
    };

    // Хешована просторова сітка: ключ комірки (ix, iy, iz) упаковується в uint64 і зберігається
    // в unordered_map. Пам'ятаються лише непорожні комірки, межі світу не потрібні.
    class SpatialHashGrid {
        private:
            struct Cell {
                CellCoord coord;
                std::vector<GameObject*> objects;
            };

            float cellSize;
            float invCellSize;
            std::unordered_map<uint64_t, Cell> cells;
            uint32_t stamp = 0;
            size_t objectCount = 0;

            CellCoord ToCell(Vector3 p) const;
            BoundingBox CellBox(const CellCoord& c) const;
            void AddToCells(GameObject* object);
            void RemoveFromCells(GameObject* object);

        public:
            explicit SpatialHashGrid(float cellSize);

            void Insert(GameObject* object);
            void Remove(GameObject* object);
            // Викликати після переміщення. Якщо діапазон комірок не змінився - лише оновлює AABB.
            void Update(GameObject* object);

            // Усі об'єкти, AABB яких перетинає box (кандидати для broad phase / запитів).
            void QueryAABB(const BoundingBox& box, std::vector<GameObject*>& out);
            // Видимі об'єкти: комірки повністю поза frustum відкидаються цілком,
            // повністю всередині - беруться без перевірки кожного об'єкта.
            void QueryFrustum(const Frustum& frustum, FrustumQueryResult& result);
            void QueryAll(std::vector<GameObject*>& out);
            void Clear();

            size_t ObjectCount() const { return objectCount; }
            size_t CellCount() const { return cells.size(); }
            float GetCellSize() const { return cellSize; }
    };

}
