#include "objects/moving_platforms/named_object.h"

struct NamedObject *MovingPlatform_FindByName(u32 name)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 i;

    for (i = 0; i < 12; i++) {
        if (manager->slots[i].name == name)
            return &manager->slots[i];
    }
    return NULL;
}
