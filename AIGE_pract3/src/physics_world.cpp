#include "physics_world.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include "physics_math.h"
#include "profiler.h"

namespace Engine {

    using namespace pm;

    namespace {
        enum Phase { PH_FORCES, PH_BVH, PH_BROAD, PH_NARROW, PH_SOLVER, PH_POSITIONS, PH_EVENTS, PH_RAYCAST, PH_COUNT };
        const char* PHASE_NAMES[PH_COUNT] = { "Integrate Forces", "BVH Build", "Broad Phase", "Narrow Phase", "Solver", "Integrate Positions", "Events", "Raycasts" };

        // Додає тривалість області видимості до накопичувача фази (мс).
        class PhaseTimer {
            private:
                float& target;
                std::chrono::high_resolution_clock::time_point start;
            public:
                explicit PhaseTimer(float& target) : target(target), start(std::chrono::high_resolution_clock::now()) {}
                ~PhaseTimer() { target += std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - start).count(); }
        };

        uint64_t PairKey(uint32_t a, uint32_t b) {
            if (a > b) std::swap(a, b);
            return ((uint64_t)a << 32) | b;
        }
    }

    PhysicsWorld::PhysicsWorld() : settings() {}
    PhysicsWorld::PhysicsWorld(const Settings& settings) : settings(settings) {}

    RigidBody* PhysicsWorld::Find(GameObject* object) {
        auto it = index.find(object);
        return it == index.end() ? nullptr : &bodies[it->second];
    }

    void PhysicsWorld::Refresh(RigidBody& b) {
        b.rotationMatrix = MatFromQuat(b.rotation);
        b.invInertiaWorld = WorldInvInertia(b.rotationMatrix, b.invInertiaLocal);
        if (b.desc.shape == ShapeType::Sphere) {
            Vector3 r = { b.desc.radius, b.desc.radius, b.desc.radius };
            b.aabb = { Sub(b.position, r), Add(b.position, r) };
        } else {
            const Mat3& R = b.rotationMatrix;
            Vector3 h = b.desc.halfExtents;
            Vector3 e = { fabsf(R.m[0]) * h.x + fabsf(R.m[1]) * h.y + fabsf(R.m[2]) * h.z,
                          fabsf(R.m[3]) * h.x + fabsf(R.m[4]) * h.y + fabsf(R.m[5]) * h.z,
                          fabsf(R.m[6]) * h.x + fabsf(R.m[7]) * h.y + fabsf(R.m[8]) * h.z };
            b.aabb = { Sub(b.position, e), Add(b.position, e) };
        }
    }

    void PhysicsWorld::SyncFromObject(RigidBody& b) {
        b.position = b.owner->GetPosition();
        b.rotation = QNormalize(b.owner->GetRotation());
        Refresh(b);
    }

    // ---------- синхронізація з ігровим світом ----------

    void PhysicsWorld::OnObjectAdded(GameObject& object) {
        const PhysicsBodyDesc* desc = object.GetPhysicsDesc();
        if (!desc) return;

        RigidBody b;
        b.id = nextId++;
        b.owner = &object;
        b.desc = *desc;
        b.enabled = false;
        if (desc->IsStatic()) {
            b.invMass = 0.0f;
            b.invInertiaLocal = { 0, 0, 0 };
        } else {
            float m = desc->material.mass;
            b.invMass = 1.0f / m;
            if (desc->shape == ShapeType::Sphere) {
                float i = 0.4f * m * desc->radius * desc->radius;
                b.invInertiaLocal = { 1.0f / i, 1.0f / i, 1.0f / i };
            } else {
                Vector3 h = desc->halfExtents;
                b.invInertiaLocal = { 3.0f / (m * (h.y * h.y + h.z * h.z)),
                                      3.0f / (m * (h.x * h.x + h.z * h.z)),
                                      3.0f / (m * (h.x * h.x + h.y * h.y)) };
            }
        }
        SyncFromObject(b);
        index[&object] = bodies.size();
        bodies.push_back(b);
        bvhDirty = true;
    }

    void PhysicsWorld::OnObjectRemoved(GameObject& object) {
        auto it = index.find(&object);
        if (it == index.end()) return;
        size_t i = it->second;
        uint32_t id = bodies[i].id;

        for (auto* map : { &currentPairs, &previousPairs }) {
            for (auto p = map->begin(); p != map->end();) {
                if (p->second.idA == id || p->second.idB == id) p = map->erase(p); else ++p;
            }
        }
        for (CollisionEvent& e : events) {
            if (e.a == &object || e.b == &object) { e.a = nullptr; e.b = nullptr; }
        }

        index.erase(it);
        if (i != bodies.size() - 1) {
            bodies[i] = bodies.back();
            index[bodies[i].owner] = i;
        }
        bodies.pop_back();
        bvhDirty = true;
    }

    void PhysicsWorld::OnObjectActivated(GameObject& object) {
        RigidBody* b = Find(&object);
        if (!b) return;
        b->enabled = true;
        SyncFromObject(*b);
        bvhDirty = true;
    }

    void PhysicsWorld::OnObjectDeactivated(GameObject& object) {
        RigidBody* b = Find(&object);
        if (!b) return;
        b->enabled = false;
        uint32_t id = b->id;
        for (auto p = previousPairs.begin(); p != previousPairs.end();) {
            if (p->second.idA == id || p->second.idB == id) {
                CollisionEvent e;
                e.type = CollisionEventType::End;
                e.a = p->second.a; e.b = p->second.b;
                e.point = p->second.point; e.normal = p->second.normal;
                events.push_back(e);
                p = previousPairs.erase(p);
            } else ++p;
        }
        bvhDirty = true;
    }

    // ---------- сили та імпульси ----------

    void PhysicsWorld::ApplyForce(GameObject* object, Vector3 force) {
        RigidBody* b = Find(object);
        if (b && !b->IsStatic()) b->force = Add(b->force, force);
    }

    void PhysicsWorld::ApplyForceAtPoint(GameObject* object, Vector3 force, Vector3 point) {
        RigidBody* b = Find(object);
        if (!b || b->IsStatic()) return;
        b->force = Add(b->force, force);
        b->torque = Add(b->torque, Cross(Sub(point, b->position), force));
    }

    // Миттєвий імпульс: Δv = J / m. Застосовується одразу, а не накопичується до кроку.
    void PhysicsWorld::ApplyImpulse(GameObject* object, Vector3 impulse) {
        RigidBody* b = Find(object);
        if (b && !b->IsStatic()) b->linearVelocity = Add(b->linearVelocity, Mul(impulse, b->invMass));
    }

    void PhysicsWorld::ApplyImpulseAtPoint(GameObject* object, Vector3 impulse, Vector3 point) {
        RigidBody* b = Find(object);
        if (!b || b->IsStatic()) return;
        b->linearVelocity = Add(b->linearVelocity, Mul(impulse, b->invMass));
        b->angularVelocity = Add(b->angularVelocity, MulVec(b->invInertiaWorld, Cross(Sub(point, b->position), impulse)));
    }

    Vector3 PhysicsWorld::GetLinearVelocity(GameObject* object) {
        RigidBody* b = Find(object);
        return b ? b->linearVelocity : Vector3{ 0, 0, 0 };
    }

    void PhysicsWorld::SetLinearVelocity(GameObject* object, Vector3 velocity) {
        RigidBody* b = Find(object);
        if (b && !b->IsStatic()) b->linearVelocity = velocity;
    }

    // ---------- основний цикл ----------

    void PhysicsWorld::OnUpdate(float deltaTime) {
        ScopeMarker marker("Physics", "Update");
        for (float& p : phaseMs) p = 0.0f;
        stats.steps = 0;

        {
            // Сили, прикладені за кадр, діють протягом кадру: Δv = F/m * dt (незалежно від кількості підкроків).
            PhaseTimer t(phaseMs[PH_FORCES]);
            for (RigidBody& b : bodies) {
                if (!b.enabled || b.IsStatic()) continue;
                b.linearVelocity = Add(b.linearVelocity, Mul(b.force, b.invMass * deltaTime));
                b.angularVelocity = Add(b.angularVelocity, Mul(MulVec(b.invInertiaWorld, b.torque), deltaTime));
                b.force = { 0, 0, 0 };
                b.torque = { 0, 0, 0 };
            }
        }

        accumulator += deltaTime;
        float maxAccumulated = settings.fixedStep * settings.maxSubSteps;
        if (accumulator > maxAccumulated) accumulator = maxAccumulated;      // уникаємо "спіралі смерті"
        while (accumulator >= settings.fixedStep) {
            Step(settings.fixedStep);
            accumulator -= settings.fixedStep;
        }

        WriteBack();
        {
            PhaseTimer t(phaseMs[PH_RAYCAST]);
            ProcessRaycasts();
        }
        {
            PhaseTimer t(phaseMs[PH_EVENTS]);
            DispatchEvents();
        }
        ReportPhases();
    }

    void PhysicsWorld::Step(float dt) {
        ++stats.steps;
        IntegrateForces(dt);
        BroadPhase();
        NarrowPhase();
        Solve(dt);
        IntegratePositions(dt);
        {
            PhaseTimer t(phaseMs[PH_EVENTS]);
            GenerateEvents();
        }
    }

    void PhysicsWorld::IntegrateForces(float dt) {
        PhaseTimer t(phaseMs[PH_FORCES]);
        float linDamp = 1.0f / (1.0f + dt * settings.linearDamping);
        float angDamp = 1.0f / (1.0f + dt * settings.angularDamping);
        int count = 0;
        for (RigidBody& b : bodies) {
            if (!b.enabled) continue;
            ++count;
            if (b.IsStatic()) continue;
            b.linearVelocity = Mul(Add(b.linearVelocity, Mul(settings.gravity, dt)), linDamp);
            b.angularVelocity = Mul(b.angularVelocity, angDamp);
        }
        stats.bodies = count;
    }

    void PhysicsWorld::RebuildBvh() {
        PhaseTimer t(phaseMs[PH_BVH]);
        std::vector<BoundingBox> boxes(bodies.size());
        std::vector<int> ids;
        ids.reserve(bodies.size());
        for (size_t i = 0; i < bodies.size(); ++i) {
            boxes[i] = bodies[i].aabb;
            if (bodies[i].enabled) ids.push_back((int)i);
        }
        bvh.Build(boxes, ids);
        stats.bvhNodes = bvh.NodeCount();
        bvhDirty = false;
    }

    // Широка фаза: BVH будується заново з AABB усіх активних тіл, потім для кожного
    // динамічного тіла шукаються кандидати. Пара (i, j) додається один раз.
    void PhysicsWorld::BroadPhase() {
        RebuildBvh();
        PhaseTimer t(phaseMs[PH_BROAD]);
        pairs.clear();
        for (size_t i = 0; i < bodies.size(); ++i) {
            const RigidBody& a = bodies[i];
            if (!a.enabled || a.IsStatic()) continue;
            bvh.Query(a.aabb, [&](int j) {
                if ((size_t)j == i) return;
                const RigidBody& b = bodies[j];
                if (!b.IsStatic() && (size_t)j < i) return;     // динамічна пара вже додана з боку меншого індексу
                pairs.emplace_back((int)i, j);
            });
        }
        stats.pairs = (int)pairs.size();
    }

    void PhysicsWorld::NarrowPhase() {
        PhaseTimer t(phaseMs[PH_NARROW]);
        contacts.clear();
        currentPairs.clear();
        for (const auto& pr : pairs) {
            const RigidBody& a = bodies[pr.first];
            const RigidBody& b = bodies[pr.second];
            Manifold m;
            if (!CollideBodies(a, b, m) || m.count == 0) continue;

            uint64_t key = PairKey(a.id, b.id);
            currentPairs[key] = { a.owner, b.owner, a.id, b.id, m.points[0], m.normal, 0.0f };
            for (int k = 0; k < m.count; ++k) {
                Contact c{};
                c.a = pr.first;
                c.b = pr.second;
                c.pair = 0;
                c.point = m.points[k];
                c.normal = m.normal;
                c.depth = m.depths[k];
                contacts.push_back(c);
            }
        }
        stats.contacts = (int)contacts.size();
    }

    // Послідовні імпульси: для кожного контакту послідовно обчислюється імпульс вздовж нормалі,
    // який приводить відносну нормальну швидкість до цільової; накопичений імпульс >= 0 (контакт не "тягне").
    void PhysicsWorld::Solve(float dt) {
        PhaseTimer t(phaseMs[PH_SOLVER]);

        for (Contact& c : contacts) {
            RigidBody& A = bodies[c.a];
            RigidBody& B = bodies[c.b];
            c.ra = Sub(c.point, A.position);
            c.rb = Sub(c.point, B.position);
            Vector3 raxn = Cross(c.ra, c.normal), rbxn = Cross(c.rb, c.normal);
            float k = A.invMass + B.invMass
                    + Dot(raxn, MulVec(A.invInertiaWorld, raxn))
                    + Dot(rbxn, MulVec(B.invInertiaWorld, rbxn));
            c.normalMass = k > 0.0f ? 1.0f / k : 0.0f;

            float vn = Dot(Sub(PointVelocity(B, c.rb), PointVelocity(A, c.ra)), c.normal);
            float e = fminf(A.desc.material.restitution, B.desc.material.restitution);
            float bounce = vn < -settings.restitutionThreshold ? -e * vn : 0.0f;
            float correction = fminf(settings.baumgarte / dt * fmaxf(c.depth - settings.slop, 0.0f), 3.0f);
            c.targetVelocity = fmaxf(bounce, correction);
            c.impulse = 0.0f;

            // тангенційні напрямки для тертя Кулона
            Vector3 n = c.normal;
            Vector3 helper = fabsf(n.x) < 0.57f ? Vector3{ 1, 0, 0 } : Vector3{ 0, 1, 0 };
            c.tangent[0] = Normalize(Cross(n, helper));
            c.tangent[1] = Cross(n, c.tangent[0]);
            c.friction = sqrtf(A.desc.material.friction * B.desc.material.friction);
            for (int k = 0; k < 2; ++k) {
                Vector3 rat = Cross(c.ra, c.tangent[k]), rbt = Cross(c.rb, c.tangent[k]);
                float kt = A.invMass + B.invMass + Dot(rat, MulVec(A.invInertiaWorld, rat)) + Dot(rbt, MulVec(B.invInertiaWorld, rbt));
                c.tangentMass[k] = kt > 0.0f ? 1.0f / kt : 0.0f;
                c.tangentImpulse[k] = 0.0f;
            }
        }

        for (int it = 0; it < settings.solverIterations; ++it) {
            for (Contact& c : contacts) {
                RigidBody& A = bodies[c.a];
                RigidBody& B = bodies[c.b];

                // тертя: імпульс вздовж дотичних обмежений конусом Кулона |Jt| <= mu * Jn
                float maxFriction = c.friction * c.impulse;
                for (int k = 0; k < 2; ++k) {
                    float vt = Dot(Sub(PointVelocity(B, c.rb), PointVelocity(A, c.ra)), c.tangent[k]);
                    float lt = -vt * c.tangentMass[k];
                    float newT = fmaxf(-maxFriction, fminf(maxFriction, c.tangentImpulse[k] + lt));
                    lt = newT - c.tangentImpulse[k];
                    c.tangentImpulse[k] = newT;
                    Vector3 Pt = Mul(c.tangent[k], lt);
                    A.linearVelocity = Sub(A.linearVelocity, Mul(Pt, A.invMass));
                    A.angularVelocity = Sub(A.angularVelocity, MulVec(A.invInertiaWorld, Cross(c.ra, Pt)));
                    B.linearVelocity = Add(B.linearVelocity, Mul(Pt, B.invMass));
                    B.angularVelocity = Add(B.angularVelocity, MulVec(B.invInertiaWorld, Cross(c.rb, Pt)));
                }

                float vn = Dot(Sub(PointVelocity(B, c.rb), PointVelocity(A, c.ra)), c.normal);
                float lambda = c.normalMass * (c.targetVelocity - vn);
                float newImpulse = fmaxf(c.impulse + lambda, 0.0f);
                lambda = newImpulse - c.impulse;
                c.impulse = newImpulse;

                Vector3 P = Mul(c.normal, lambda);
                A.linearVelocity = Sub(A.linearVelocity, Mul(P, A.invMass));
                A.angularVelocity = Sub(A.angularVelocity, MulVec(A.invInertiaWorld, Cross(c.ra, P)));
                B.linearVelocity = Add(B.linearVelocity, Mul(P, B.invMass));
                B.angularVelocity = Add(B.angularVelocity, MulVec(B.invInertiaWorld, Cross(c.rb, P)));
            }
        }

        for (const Contact& c : contacts) {
            uint64_t key = PairKey(bodies[c.a].id, bodies[c.b].id);
            currentPairs[key].impulse += c.impulse;
        }
    }

    void PhysicsWorld::IntegratePositions(float dt) {
        PhaseTimer t(phaseMs[PH_POSITIONS]);
        for (RigidBody& b : bodies) {
            if (!b.enabled || b.IsStatic()) continue;
            b.position = Add(b.position, Mul(b.linearVelocity, dt));
            Quaternion w = { b.angularVelocity.x, b.angularVelocity.y, b.angularVelocity.z, 0.0f };
            Quaternion dq = QMul(w, b.rotation);
            b.rotation = QNormalize({ b.rotation.x + 0.5f * dt * dq.x, b.rotation.y + 0.5f * dt * dq.y,
                                      b.rotation.z + 0.5f * dt * dq.z, b.rotation.w + 0.5f * dt * dq.w });
            Refresh(b);
        }
        bvhDirty = true;
    }

    // ---------- події ----------

    void PhysicsWorld::GenerateEvents() {
        for (const auto& entry : currentPairs) {
            if (previousPairs.find(entry.first) != previousPairs.end()) continue;
            const PairInfo& p = entry.second;
            CollisionEvent e;
            e.type = CollisionEventType::Begin;
            e.a = p.a; e.b = p.b;
            e.point = p.point; e.normal = p.normal;
            e.impulse = p.impulse;
            events.push_back(e);
        }
        for (const auto& entry : previousPairs) {
            if (currentPairs.find(entry.first) != currentPairs.end()) continue;
            const PairInfo& p = entry.second;
            CollisionEvent e;
            e.type = CollisionEventType::End;
            e.a = p.a; e.b = p.b;
            e.point = p.point; e.normal = p.normal;
            events.push_back(e);
        }
        previousPairs = currentPairs;
    }

    void PhysicsWorld::DispatchEvents() {
        std::vector<CollisionEvent> batch;
        batch.swap(events);
        for (const CollisionEvent& e : batch) {
            if (!e.a || !e.b) continue;
            for (const EventHandler& h : handlers) h(e);
            e.a->OnCollision(e);
            CollisionEvent swapped = e;
            swapped.a = e.b;
            swapped.b = e.a;
            swapped.normal = Neg(e.normal);
            e.b->OnCollision(swapped);
        }
    }

    void PhysicsWorld::WriteBack() {
        for (RigidBody& b : bodies) {
            if (!b.enabled || b.IsStatic()) continue;
            b.owner->SetPosition(b.position);
            b.owner->SetRotation(b.rotation);
        }
    }

    // ---------- запити променем ----------

    RaycastHit PhysicsWorld::Raycast(Ray ray, float maxDistance) {
        RaycastHit result;
        ray.direction = Normalize(ray.direction);
        if (Length(ray.direction) < 0.5f) return result;
        if (bvhDirty) RebuildBvh();
        bvh.RayQuery(ray, maxDistance, [&](int i, float best) {
            float dist;
            Vector3 normal;
            if (RaycastBody(bodies[i], ray, best, dist, normal) && dist <= best) {
                result.hit = true;
                result.object = bodies[i].owner;
                result.distance = dist;
                result.normal = normal;
                result.point = Add(ray.position, Mul(ray.direction, dist));
                return dist;
            }
            return best;
        });
        return result;
    }

    void PhysicsWorld::RequestRaycast(Ray ray, float maxDistance, RaycastCallback callback) {
        raycastRequests.push_back({ ray, maxDistance, std::move(callback) });
    }

    void PhysicsWorld::ProcessRaycasts() {
        if (raycastRequests.empty()) return;
        std::vector<RaycastRequest> batch;
        batch.swap(raycastRequests);
        for (RaycastRequest& r : batch) {
            RaycastHit hit = Raycast(r.ray, r.maxDistance);
            if (r.callback) r.callback(hit);
        }
    }

    // Фази фізики накопичуються за всі підкроки кадру і показуються в профайлері як вкладені маркери.
    void PhysicsWorld::ReportPhases() {
        for (int i = 0; i < PH_COUNT; ++i) {
            int marker = Profiler::BeginMarker(PHASE_NAMES[i], "Physics");
            Profiler::EndMarker(marker, phaseMs[i]);
        }
    }

}
