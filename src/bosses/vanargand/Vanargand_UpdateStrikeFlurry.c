#include "bosses/vanargand/vanargand_pair_attack.h"
#include "bosses/vanargand/paired_scene_actor.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
// confidence=low: command 9 alternates the selected pair halves for six timed attacks.
void Vanargand_SetPendingCue(void *, u16);
void Vanargand_SetPairedMotionParameter(u8 *, u32);
static inline s32 RandomValue(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    return *(u16 *)((gRandomIndex << 1) + (u32)gRandomTable);
}
void Vanargand_UpdateStrikeFlurry(struct VanargandPairAttack *p)
{
    s32 callbackResult;
    s32 phase;
    u32 mask;
    if (p->lowered == 1) {
        u32 mask = 0x40000;
        p->base.actionFlags |= mask;
    }
    mask = 0x40;
    p->base.actionFlags |= mask;
    Vanargand_SetPendingCue(p, 0);
    callbackResult = p->base.actionTryUpdate(p);
    if ((s16)callbackResult > 0)
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = callbackResult;
        p->base.reactionPhase = callbackResult;
        p->base.reactionTimer = callbackResult;
        p->repeats = callbackResult;
        Vanargand_SetPairedMotionParameter((u8 *)p->pair, p->strikeAttack);
    }
    phase = p->base.reactionPhase;
    switch (phase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 7);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                p->selected = (RandomValue() >> 4) & 1;
                p->base.reactionPhase = 1;
                p->base.reactionTimer = phase;
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0)
                PairedSceneActor_ApplyToSelectedHalves(p->pair, p->selected + 1, 9);
            if (++p->base.reactionTimer > 50) {
                if (++p->repeats > 5) {
                    p->base.reactionPhase = 2;
                    p->base.reactionTimer = 0;
                } else {
                    p->selected = (p->selected + 1) & 1;
                    p->base.reactionPhase = 1;
                    p->base.reactionTimer = callbackResult;
                }
            }
            break;
        case 2:
            if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                if (++p->base.reactionTimer > 15) {
                    p->base.reactionPhase = 3;
                    p->base.reactionTimer = callbackResult;
                }
            }
            break;
        case 3:
            p->base.actionFinished = 1;
            break;
    }
}
