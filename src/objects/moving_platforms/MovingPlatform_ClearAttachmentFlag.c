#include "objects/moving_platforms/named_object.h"

static inline u8 isActive(u32 *mask, s32 index)
{
    u32 bit = 1 << index;
    if (*mask & bit)
        return 1;
    return 0;
}

void MovingPlatform_ClearAttachmentFlag(u32 name, s32 tether)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 i;

    if (manager->used) {
        for (i = 0; i < 12; i++) {
            if (isActive(&manager->used, i)) {
                if (manager->slots[i].name == name) {
                    if (!tether)
                        (manager->slots + i)->flags &= ~8;
                    else
                        (manager->slots + i)->flags &= ~16;
                    break;
                }
            }
        }
    }
}
