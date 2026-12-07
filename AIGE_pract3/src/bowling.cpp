#include "bowling.h"
#include <cmath>
#include <raymath.h>
#include "input.h"
#include "physics_math.h"

namespace Engine {

    namespace {
        constexpr float GROUND_TOP = 0.5f;                              // верх платформи
        const Vector3 PIN_HALF = { 0.25f, 0.9f, 0.25f };
        constexpr float PIN_MASS = 1.5f;
        constexpr float BALL_START_Z = 16.0f;
    }

    BowlingScene::BowlingScene(GameWorld& world, PhysicsWorld& physics, GameCamera& camera, LogManager& eventLog)
        : world(world), physics(physics), camera(camera), eventLog(eventLog) {
        cubeModel = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
        sphereModel = LoadModelFromMesh(GenMeshSphere(0.5f, 24, 24));

        // кулю рахуємо як "кеглеве" зіткнення будь-якого іншого тіла, крім підлоги
        physics.AddEventHandler([this](const CollisionEvent& e) {
            if (e.type != CollisionEventType::Begin || !ball) return;
            GameObject* other = e.a == ball ? e.b : (e.b == ball ? e.a : nullptr);
            if (other && other != ground) ++ballPinContacts;
        });
    }

    BowlingScene::~BowlingScene() {
        UnloadModel(cubeModel);
        UnloadModel(sphereModel);
    }

    void BowlingScene::Clear() {
        for (GameObject* object : objects) world.Remove(object);
        objects.clear();
        pins.clear();
        ground = nullptr;
        ball = nullptr;
        aimValid = false;
        shots = 0;
        ballPinContacts = 0;
    }

    void BowlingScene::AddPin(Vector3 position) {
        PhysicsProp& pin = world.Add<PhysicsProp>(&cubeModel, position, Quaternion{ 0, 0, 0, 1 },
            PhysicsBodyDesc::Box(PIN_HALF, PIN_MASS, 0.3f, 0.5f), Color{ 240, 240, 235, 255 });
        objects.push_back(&pin);
        pins.push_back(&pin);
    }

    void BowlingScene::Build(BowlingVariant newVariant) {
        Clear();
        variant = newVariant;
        bool small = variant == BowlingVariant::Small;

        // фізична підлога (невидима: малюється платформа) і візуальна доріжка
        ground = &world.Add<PhysicsProp>(&cubeModel, Vector3{ 0, 0, 0 }, Quaternion{ 0, 0, 0, 1 },
            PhysicsBodyDesc::Box({ 50.0f, 0.5f, 50.0f }, 0.0f, 0.2f, 0.5f), WHITE, false);
        objects.push_back(ground);
        float laneWidth = small ? 6.0f : 15.0f;
        objects.push_back(&world.Add<StaticCube>(Vector3{ 0, GROUND_TOP + 0.005f, 0 }, Quaternion{ 0, 0, 0, 1 },
            Vector3{ laneWidth, 0.01f, 40.0f }, Color{ 196, 154, 108, 255 }));

        // куля
        ballRadius = small ? 0.6f : 1.8f;
        ballMass = small ? 6.0f : 60.0f;
        shotSpeed = small ? 16.0f : 14.0f;
        ball = &world.Add<PhysicsProp>(&sphereModel, Vector3{ 0, GROUND_TOP + ballRadius + 0.001f, BALL_START_Z }, Quaternion{ 0, 0, 0, 1 },
            PhysicsBodyDesc::Sphere(ballRadius, ballMass, 0.2f, 0.1f), Color{ 40, 70, 200, 255 });
        objects.push_back(ball);

        // кеглі
        float y = GROUND_TOP + PIN_HALF.y + 0.001f;
        if (small) {
            const float spacing = 1.2f;
            for (int row = 0; row < 4; ++row)
                for (int i = 0; i <= row; ++i)
                    AddPin({ (i - row * 0.5f) * spacing, y, -10.0f - row * spacing * 0.9f });
            camera.SetPosition({ 0.0f, 2.5f, BALL_START_Z + 5.0f });
            camera.SetLookTarget({ 0.0f, 1.0f, -10.0f });
        } else {
            const float spacing = 1.1f;
            for (int row = 0; row < 10; ++row)
                for (int i = 0; i < 10; ++i)
                    AddPin({ (i - 4.5f) * spacing, y, -8.0f - row * spacing });
            camera.SetPosition({ 0.0f, 5.0f, BALL_START_Z + 9.0f });
            camera.SetLookTarget({ 0.0f, 1.0f, -12.0f });
        }

        eventLog.AddLog(std::string("Bowling: ") + (small ? "small ball, 10 pins" : "big ball, 100 pins"));
    }

    void BowlingScene::Update(float deltaTime) {
        if (IsKeyPressed(keyMap.sceneSmall)) Build(BowlingVariant::Small);
        else if (IsKeyPressed(keyMap.sceneLarge)) Build(BowlingVariant::Large);
        else if (IsKeyPressed(keyMap.sceneReset)) Build(variant);
        if (IsKeyPressed(keyMap.shootBall)) Shoot();

        // приціл: запит на перетин з променем від кулі вздовж напрямку пострілу (виконає фізика в наступному оновленні)
        if (ball) {
            Vector3 dir = pm::Normalize(pm::Sub(ball->GetPosition(), camera.GetCamera().position));
            Vector3 origin = pm::Add(ball->GetPosition(), pm::Mul(dir, ballRadius + 0.02f));
            physics.RequestRaycast(Ray{ origin, dir }, 200.0f, [this, origin](const RaycastHit& hit) {
                aimValid = hit.hit;
                aimOrigin = origin;
                aimHit = hit;
            });
        }
    }

    void BowlingScene::Shoot() {
        if (!ball) return;
        Vector3 dir = pm::Normalize(pm::Sub(ball->GetPosition(), camera.GetCamera().position));
        physics.ApplyImpulse(ball, pm::Mul(dir, ballMass * shotSpeed));     // миттєвий імпульс J = m * v
        ++shots;
        eventLog.AddLog("Shot! impulse = " + std::to_string((int)(ballMass * shotSpeed)));
    }

    int BowlingScene::CountFallenPins() const {
        int fallen = 0;
        for (const PhysicsProp* pin : pins) {
            Quaternion q = pin->GetRotation();
            float upY = 1.0f - 2.0f * (q.x * q.x + q.z * q.z);      // y-компонента повернутої осі "вгору"
            if (upY < 0.7f || pin->GetPosition().y < 0.3f) ++fallen;
        }
        return fallen;
    }

    void BowlingScene::Draw3D() {
        if (aimValid) {
            DrawLine3D(aimOrigin, aimHit.point, Fade(YELLOW, 0.8f));
            DrawSphere(aimHit.point, 0.15f, YELLOW);
        }
    }

    void BowlingScene::DrawUI() {
        float x = 15.0f;
        float y = (float)GetScreenHeight() - 95.0f;
        const PhysicsWorld::Stats& s = physics.GetStats();
        DrawText(TextFormat("Bowling: %s | pins down: %d / %d | ball contacts: %d | shots: %d",
            variant == BowlingVariant::Small ? "small ball, 10 pins" : "big ball, 100 pins",
            CountFallenPins(), (int)pins.size(), ballPinContacts, shots), (int)x, (int)y, 18, WHITE);
        DrawText(TextFormat("Physics: bodies %d | pairs %d | contacts %d | steps/frame %d | BVH nodes %d",
            s.bodies, s.pairs, s.contacts, s.steps, s.bvhNodes), (int)x, (int)y + 24, 18, WHITE);
        DrawText("SPACE - shoot | ENTER - reset | F8 - small scene | F9 - large scene | WASD - camera", (int)x, (int)y + 48, 18, LIGHTGRAY);
    }

}
