#include "objects/moving_platforms/named_object.h"
#include "objects/moving_platforms/named_object_flags.h"

u32 MovingPlatform_IsMapCellOccupied(u32 cell)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 i;
    for (i = 0; i < 12; i++) {
        if (NamedObjectFlags_Has(1, &manager->slots[i].flags)) {
            if (manager->slots[i].registration.index == cell)
                return 1;
        }
    }
    return 0;
}
