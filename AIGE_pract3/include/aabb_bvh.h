#pragma once
#include <functional>
#include <vector>
#include <raylib.h>

namespace Engine {

    // Статичний BVH з AABB: будується з нуля зверху вниз (поділ за медіаною по найдовшій осі)
    // і не змінюється до наступної перебудови. Листя - індекси тіл.
    class AabbBvh {
        private:
            struct Node {
                BoundingBox box;
                int left = -1, right = -1;      // -1 - немає (листок)
                int item = -1;                  // індекс елемента для листка
            };
            std::vector<Node> nodes;
            std::vector<int> order;             // тимчасовий буфер індексів
            std::vector<BoundingBox> boxes;

            int BuildRange(int begin, int end);
        public:
            void Build(const std::vector<BoundingBox>& itemBoxes, const std::vector<int>& itemIds);
            void Clear() { nodes.clear(); }
            bool Empty() const { return nodes.empty(); }
            int NodeCount() const { return (int)nodes.size(); }

            // Усі елементи, AABB яких перетинає box.
            void Query(const BoundingBox& box, const std::function<void(int)>& visit) const;
            // Елементи, AABB яких перетинає промінь у межах [0, maxDistance]; visit повертає
            // нову (меншу) maxDistance, якщо знайдено ближче влучання, інакше поточну.
            void RayQuery(const Ray& ray, float maxDistance, const std::function<float(int, float)>& visit) const;
    };

}
