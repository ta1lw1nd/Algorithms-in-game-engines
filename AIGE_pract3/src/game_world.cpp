#include <algorithm>
#include "game_world.h"
#include "log_manager.h"
#include "profiler.h"
#include "raylib.h"

namespace Engine {
    GameWorld::GameWorld(LogManager& eventLog, float cellSize) : eventLog(eventLog), grid(cellSize) {}

    void GameWorld::Register(GameObject& object) {
        object.world = this;
        for (IWorldListener* l : listeners) l->OnObjectAdded(object);
        if (object.IsActive()) Activate(object);
    }

    void GameWorld::Activate(GameObject& object) {
        if (object.tracked) return;
        object.tracked = true;
        if (object.IsRenderable()) grid.Insert(&object);
        if (object.IsDynamic()) {
            object.dynamicIndex = (int)activeDynamics.size();
            activeDynamics.push_back(&object);
        }
        for (IWorldListener* l : listeners) l->OnObjectActivated(object);
    }

    void GameWorld::Deactivate(GameObject& object) {
        if (!object.tracked) return;
        object.tracked = false;
        grid.Remove(&object);
        if (object.dynamicIndex >= 0) {
            GameObject* last = activeDynamics.back();
            activeDynamics[object.dynamicIndex] = last;
            last->dynamicIndex = object.dynamicIndex;
            activeDynamics.pop_back();
            object.dynamicIndex = -1;
        }
        for (IWorldListener* l : listeners) l->OnObjectDeactivated(object);
    }

    void GameWorld::Sync(GameObject& object) {
        if (object.IsActive()) Activate(object); else Deactivate(object);
    }

    void GameWorld::OnActiveChanged(GameObject* object) {
        // під час циклу Update не чіпаємо activeDynamics (ітерація триває) - відкладаємо
        if (updating) pendingSync.push_back(object);
        else Sync(*object);
    }

    void GameWorld::Update(float deltaTime) {
        {
            ScopeMarker marker("Objects Update", "Update");
            updating = true;
            for (size_t i = 0; i < activeDynamics.size(); ++i) {
                GameObject* object = activeDynamics[i];
                if (object->IsActive()) object->Update(deltaTime);
            }
            updating = false;
            for (GameObject* object : pendingSync) Sync(*object);
            pendingSync.clear();
        }

        for (IWorldListener* l : listeners) l->OnUpdate(deltaTime);

        {
            ScopeMarker marker("Spatial Update", "Update");
            for (GameObject* object : activeDynamics) {
                if (object->IsRenderable()) grid.Update(object);
            }
        }
    }

    void GameWorld::Remove(GameObject* object) {
        Deactivate(*object);
        pendingSync.erase(std::remove(pendingSync.begin(), pendingSync.end(), object), pendingSync.end());
        for (IWorldListener* l : listeners) l->OnObjectRemoved(*object);
        auto it = std::find_if(objects.begin(), objects.end(),
            [object](const std::unique_ptr<GameObject>& p) { return p.get() == object; });
        if (it != objects.end()) {
            *it = std::move(objects.back());
            objects.pop_back();
        }
    }

    void GameWorld::Draw(Renderer& renderer) {
        frustumResult.Clear();
        {
            ScopeMarker marker("Spatial Cull", "Render");
            if (renderer.IsCullingEnabled()) grid.QueryFrustum(renderer.GetFrustum(), frustumResult);
            else grid.QueryAll(frustumResult.visible);
        }

        int visible = (int)frustumResult.visible.size();
        renderer.SetStats(visible, (int)grid.ObjectCount() - visible, (int)grid.CellCount(), (int)frustumResult.culledCells.size());
        if (renderer.IsDebugEnabled()) {
            for (const CulledCell& cell : frustumResult.culledCells) renderer.AddDebugItem(cell.box, false);
            for (GameObject* object : frustumResult.visible) renderer.AddDebugItem(object->Spatial().box, true);
        }

        {
            ScopeMarker marker("Draw Objects", "Render");
            for (GameObject* object : frustumResult.visible) object->Draw();
        }
    }

}
