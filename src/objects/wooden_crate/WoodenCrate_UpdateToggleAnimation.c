#include "global.h"
#include "engine/video/display_animation.h"
#include "engine/video/display_sprite_playback.h"
#include "scene/collision/contact_actor.h"
#include "engine/ram.h"
#include "script/script_call_arguments_layout.h"
#include "objects/wooden_crate/wooden_crate.h"
struct WoodenCrateManager *WoodenCrate_GetOrCreateManager(void);
struct WoodenCrate *WoodenCrate_AllocateSlot(struct WoodenCrateManager *);
void WoodenCrate_InitCollider(struct WoodenCrate *);
void WoodenCrate_UpdatePaletteTimers(struct WoodenCrate *);
void WoodenCrate_SetFlags(struct WoodenCrate *, u16);
u8 WoodenCrate_HasFlags(struct WoodenCrate *, s32);
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
s32 Script_GetKeywordValue(s32, s32);
// confidence=low: finishes the opening/closing animation and invokes its script with crate name and flags.
void WoodenCrate_UpdateToggleAnimation(struct WoodenCrateManager *manager,
                                       struct WoodenCrate *crate)
{
    WoodenCrate_UpdatePaletteTimers(crate);
    if (PlayerCue_StepSequenceEnded((struct ContactSwarmSprite *)crate, &crate->animation)) {
        s32 values[2];
        struct ScriptCallArguments args;
        if (crate->animation.flags & 4) {
            Anim_SetSequence(&crate->animation, manager->animationData, 0, (u8)crate->palette,
                             crate->sequenceFlags);
            WoodenCrate_SetFlags(crate, 1);
        } else {
            Anim_SetSequence(&crate->animation, manager->animationData, 2, (u8)crate->palette,
                             crate->sequenceFlags);
            WoodenCrate_SetFlags(crate, 2);
        }
        crate->state = 1;
        crate->changed = 1;
        values[0] = crate->name;
        values[1] = crate->crateFlags;
        args.values = values;
        args.count = 2;
        if (crate->toggleScript)
            Script_Call(crate->toggleScript, &args);
    }
}
