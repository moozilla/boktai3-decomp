#include "global.h"
#include "scene/collision/scene_body_registry.h"
void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
void Task_Kill(void *);
s32 SceneBody_InitRegistry(void *, u32, u32);
void SceneBody_UpdateRegistryTask(void);
void SceneBody_DestroyRegistryTask(void);
void *SceneBody_CreateRegistryTask(u32 ignoredA, u32 ignoredB)
{
    void *registry;
    if (gSceneBodyRegistry != 0)
        return gSceneBodyRegistry;
    registry = Task_Create(2, 0x20);
    if (registry) {
        Task_SetCallbacks(registry, SceneBody_UpdateRegistryTask, SceneBody_DestroyRegistryTask);
        if (SceneBody_InitRegistry(registry, ignoredA, ignoredB) < 0) {
            Task_Kill(registry);
            return 0;
        }
    }
    return registry;
}
