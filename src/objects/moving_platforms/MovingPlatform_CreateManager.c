#include "objects/moving_platforms/named_object.h"

s32 MovingPlatform_InitManager(struct NamedObjectManager *);
u32 MovingPlatform_UpdatePool(struct NamedObjectManager *);
u32 MovingPlatform_Destroy(struct NamedObjectManager *);

struct NamedObjectManager *MovingPlatform_CreateManager(void)
{
    struct NamedObjectManager *manager;

    if (gNamedActorManager)
        return gNamedActorManager;
    manager = Task_Create(5, sizeof(*manager));
    if (manager) {
        Task_SetCallbacks(manager, (void (*)(void *))MovingPlatform_UpdatePool,
                          (void (*)(void *))MovingPlatform_Destroy);
        if (MovingPlatform_InitManager(manager) < 0) {
            Task_Kill(manager);
            return NULL;
        }
    }
    return manager;
}
