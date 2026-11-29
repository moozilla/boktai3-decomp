#include "global.h"
#include "engine/ram.h"
#include "objects/wooden_crate/wooden_crate.h"

void Sprite_Remove(void *);
void Collider_Remove(void *);

u32 WoodenCrate_DestroyManager(struct WoodenCrateManager *manager)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        if (WoodenCrateManager_IsSlotUsed(manager, i)) {
            Sprite_Remove(&manager->slots[i]);
            Collider_Remove(&manager->slots[i].collider);
        }
    }
    gWoodenCrateManager = 0;
    return 0;
}
