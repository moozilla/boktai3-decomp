#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/wooden_crate/wooden_crate.h"

u8 WoodenCrate_HasFlags(struct WoodenCrate *, s32);
void WoodenCrate_ClearFlags(struct WoodenCrate *, u16);

void WoodenCrate_BeginToggleAnimation(struct WoodenCrate *crate)
{
    struct WoodenCrateManager *manager = (struct WoodenCrateManager *)gWoodenCrateManager;

    Sound_PlaySong(0x14C);
    if (crate->state == 2) {
        if (crate->animation.flags & 4)
            crate->animation.flags &= ~4;
        else
            crate->animation.flags |= 4;
        crate->animation.elapsed = crate->animation.duration - crate->animation.elapsed;
    } else {
        if (WoodenCrate_HasFlags(crate, 1)) {
            Anim_SetSequence(&crate->animation, manager->animationData, 1, (u8)crate->palette,
                             crate->sequenceFlags);
            WoodenCrate_ClearFlags(crate, 1);
        } else {
            Anim_SetSequence(&crate->animation, manager->animationData, 1, (u8)crate->palette,
                             crate->sequenceFlags | 4);
            WoodenCrate_ClearFlags(crate, 2);
        }
        crate->state = 2;
    }
}
