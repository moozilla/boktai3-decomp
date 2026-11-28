#include "objects/moving_platforms/named_object.h"

struct NamedObject *MovingPlatform_GetFollowTarget(void)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 i;

    for (i = 0; i < 12; i++) {
        if (manager->followName == manager->slots[i].name)
            return &manager->slots[i];
    }
    return NULL;
}
