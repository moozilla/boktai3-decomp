#include "global.h"
#include "engine/video/display_animation.h"
#include "player/cutscene/player_cue_sequence.h"
#include "objects/wooden_crate/wooden_crate.h"

void WoodenCrate_UpdatePaletteTimers(struct WoodenCrate *);
void WoodenCrate_CheckTrigger(struct WoodenCrate *);
void WoodenCrate_UpdateShake(struct WoodenCrate *);

void WoodenCrate_Update(void *unused, struct WoodenCrate *crate)
{
    if (crate->changed) {
        crate->triggerCount = 0;
        crate->flags &= ~1;
        crate->changed = 0;
    }
    PlayerCue_StepSequence((struct ContactSwarmSprite *)crate, &crate->animation);
    WoodenCrate_UpdatePaletteTimers(crate);
    WoodenCrate_CheckTrigger(crate);
    WoodenCrate_UpdateShake(crate);
    crate->triggerCount++;
}
