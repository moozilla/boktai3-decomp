#include "global.h"
#include "engine/word_flags.h"
#include "objects/wooden_crate/wooden_crate.h"

u8 WoodenCrate_HasFlags(struct WoodenCrate *, s32);
void WoodenCrate_SetFlags(struct WoodenCrate *, u16);
void WoodenCrate_BeginToggleAnimation(struct WoodenCrate *);
void Sound_PlaySong(u32);
void Script_Call(u32, void *);

static inline void WoodenCrate_Shake(struct WoodenCrate *crate)
{
    if (!crate->shakeTimer)
        Sound_PlaySong(0x14D);
    crate->shakeTimer = 10;
}

void WoodenCrate_ReactToHit(struct ContactCollider *hit, void *unused, struct WoodenCrate *crate)
{
    struct WoodenCrate *self;

    self = crate;
    if (WoodenCrate_HasFlags(crate, 16))
        WoodenCrate_Shake(crate);
    else if (!Flags_MaskedWord(0x17, &hit->statRewardFlags))
        WoodenCrate_Shake(crate);
    else if (!crate->collider.responseValue) {
        crate->flashTimer = 3;
        crate->collider.responseValue = 24;
        if (crate->releaseScript)
            Script_Call(crate->releaseScript, 0);
        WoodenCrate_BeginToggleAnimation(self);
        if (WoodenCrate_HasFlags(self, 8))
            WoodenCrate_SetFlags(self, 16);
    }
}
