#include "objects/warp_circle/warp_circle.h"
#include "engine/input.h"
#include "engine/engine_globals.h"
#include "player/player.h"
#include "engine/word_flags.h"
extern u32 gPlayerSlotStatus[4];
s32 WarpCircle_IsPlayerNearby(struct WarpCircle *);
void Sound_PlaySong(u32);
void AnimData_SelectPaletteBank(void *, u32);
void PlayerCue_WalkTo(u8 *, struct WarpCirclePosition *, u32, u32);
void WarpCircle_TickIdle(struct WarpCircle *actor)
{
    if (!(gEngineFlags & 0x200) && actor->interactionDelay <= 9)
        actor->interactionDelay++;
    if (WarpCircle_IsPlayerNearby(actor)) {
        if (!actor->interactionEnabled) {
            if (Flags_MaskedWord(1, gPlayerSlotStatus) && gPlayers[0]->tetherMode != 0x1D &&
                gPlayers[0]->tetherMode != 0x1E && (gPadState[0].pressed & A_BUTTON))
                Sound_PlaySong(0x124);
        } else {
            if (actor->proximityState != 1) {
                Sound_PlaySong(0x198);
                actor->proximityState = 1;
            }
            if (actor->animationPhase <= 7)
                actor->animationPhase++;
            if (actor->lift <= 22)
                actor->lift += 2;
            else
                actor->lift = 24;
            if (Flags_MaskedWord(1, gPlayerSlotStatus) && (gPadState[0].pressed & A_BUTTON)) {
                if (!WordFlags_Test(&gPlayers[0]->statusFlags, 0x100000) &&
                    actor->interactionDelay > 9) {
                    actor->animationPhase = 8;
                    PlayerCue_WalkTo((void *)gPlayers[0], &actor->world, 0, 4);
                    WarpCircle_SetUpdate(actor, WarpCircle_BeginPlayerInteraction);
                }
            }
        }
    } else {
        if (actor->proximityState) {
            Sound_PlaySong(0x199);
            actor->proximityState = 0;
        }
        if (actor->animationPhase)
            actor->animationPhase--;
        if (actor->lift > 2)
            actor->lift -= 2;
        else
            actor->lift = 0;
    }
    if (!actor->lift)
        actor->sprite.flags |= 1;
    else {
        actor->sprite.flags &= ~1;
        actor->sprite.position.y = actor->world.y + actor->lift;
    }
    if (actor->animationPhase > 7)
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase + 2);
    else if (actor->animationPhase)
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase + 1);
    else
        AnimData_SelectPaletteBank(actor->graphics, actor->paletteBase);
}
