#include "aabb_bvh.h"
#include <algorithm>
#include <cmath>

namespace Engine {

    namespace {
        BoundingBox Merge(const BoundingBox& a, const BoundingBox& b) {
            return { { fminf(a.min.x, b.min.x), fminf(a.min.y, b.min.y), fminf(a.min.z, b.min.z) },
                     { fmaxf(a.max.x, b.max.x), fmaxf(a.max.y, b.max.y), fmaxf(a.max.z, b.max.z) } };
        }

        bool Overlap(const BoundingBox& a, const BoundingBox& b) {
            return a.min.x <= b.max.x && a.max.x >= b.min.x
                && a.min.y <= b.max.y && a.max.y >= b.min.y
                && a.min.z <= b.max.z && a.max.z >= b.min.z;
        }

        float C(const Vector3& v, int axis) { return axis == 0 ? v.x : (axis == 1 ? v.y : v.z); }

        // Slab-тест променя з AABB. Повертає true і відстань входу.
        bool RayBox(const Ray& ray, const BoundingBox& box, float maxDistance, float& tOut) {
            float tmin = 0.0f, tmax = maxDistance;
            for (int a = 0; a < 3; ++a) {
                float o = C(ray.position, a), d = C(ray.direction, a);
                float lo = C(box.min, a), hi = C(box.max, a);
                if (fabsf(d) < 1e-9f) {
                    if (o < lo || o > hi) return false;
                } else {
                    float t1 = (lo - o) / d, t2 = (hi - o) / d;
                    if (t1 > t2) std::swap(t1, t2);
                    tmin = fmaxf(tmin, t1);
                    tmax = fminf(tmax, t2);
                    if (tmin > tmax) return false;
                }
            }
            tOut = tmin;
            return true;
        }
    }

    int AabbBvh::BuildRange(int begin, int end) {
        int index = (int)nodes.size();
        nodes.emplace_back();
        BoundingBox box = boxes[order[begin]];
        for (int i = begin + 1; i < end; ++i) box = Merge(box, boxes[order[i]]);
        nodes[index].box = box;

        if (end - begin == 1) {
            nodes[index].item = order[begin];
            return index;
        }

        Vector3 ext = { box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z };
        int axis = (ext.x >= ext.y && ext.x >= ext.z) ? 0 : (ext.y >= ext.z ? 1 : 2);
        int mid = (begin + end) / 2;
        std::nth_element(order.begin() + begin, order.begin() + mid, order.begin() + end, [&](int a, int b) {
            return C(boxes[a].min, axis) + C(boxes[a].max, axis) < C(boxes[b].min, axis) + C(boxes[b].max, axis);
        });
        int l = BuildRange(begin, mid);
        int r = BuildRange(mid, end);
        nodes[index].left = l;
        nodes[index].right = r;
        return index;
    }

    void AabbBvh::Build(const std::vector<BoundingBox>& itemBoxes, const std::vector<int>& itemIds) {
        nodes.clear();
        if (itemBoxes.empty() || itemIds.empty()) return;
        boxes = itemBoxes;
        order = itemIds;
        nodes.reserve(itemBoxes.size() * 2);
        BuildRange(0, (int)order.size());
    }

    void AabbBvh::Query(const BoundingBox& box, const std::function<void(int)>& visit) const {
        if (nodes.empty()) return;
        int stack[64];
        int top = 0;
        stack[top++] = 0;
        while (top > 0) {
            const Node& n = nodes[stack[--top]];
            if (!Overlap(n.box, box)) continue;
            if (n.item >= 0) { visit(n.item); continue; }
            stack[top++] = n.left;
            stack[top++] = n.right;
        }
    }

    void AabbBvh::RayQuery(const Ray& ray, float maxDistance, const std::function<float(int, float)>& visit) const {
        if (nodes.empty()) return;
        int stack[64];
        int top = 0;
        stack[top++] = 0;
        float best = maxDistance;
        while (top > 0) {
            const Node& n = nodes[stack[--top]];
            float t;
            if (!RayBox(ray, n.box, best, t)) continue;
            if (n.item >= 0) { best = visit(n.item, best); continue; }
            stack[top++] = n.left;
            stack[top++] = n.right;
        }
    }

}
