#include "engine/engine.h"
#include "scene/collision/scene_actor_contacts.h"

/* The manager is shared. Only its first owner selects the resource. */
struct SceneActorContactManager *SceneActorContacts_Create(u16 id)
{
    struct SceneActorContactManager *manager;
    if (gSceneActorContactManager)
        return gSceneActorContactManager;
    manager = Task_Create(8, sizeof(*manager));
    if (manager) {
        Task_SetCallbacks(manager, (void (*)(void *))SceneActorContacts_Update,
                          (void (*)(void *))SceneActorContacts_Destroy);
        if (SceneActorContacts_SetOwner(manager, id) < 0) {
            Task_Kill(manager);
            return NULL;
        }
    }
    return manager;
}
