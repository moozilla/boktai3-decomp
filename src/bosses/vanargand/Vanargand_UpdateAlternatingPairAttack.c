#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
// confidence=low: paired commands 7 and 8 appear to prepare and alternate attacks.
void Vanargand_SetPendingCue(void *, u16);
u8 Callback_InvokeActor(void *, void *);
void Vanargand_SetPairedMotionParameter(void *, u16);
static inline s32 RandomValue(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    return *(u16 *)((gRandomIndex << 1) + (u32)gRandomTable);
}
void Vanargand_UpdateAlternatingPairAttack(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    u32 mask = 0x40;
    p->base.actionFlags |= mask;
    Vanargand_SetPendingCue(p, 0);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
        p->selected = (RandomValue() >> 3) % 2;
        Vanargand_SetPairedMotionParameter(p->pair, p->strikeAttack);
    }
    if (Callback_InvokeActor(p, p->base.actionTryUpdate))
        return;
    switch (p->base.reactionPhase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 7);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = 0;
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0) {
                if (p->selected == 0)
                    PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, 8);
                else
                    PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, 8);
            }
            if (++p->base.reactionTimer > 60) {
                u8 next = 2;
                p->base.reactionPhase = next;
                p->base.reactionTimer = 0;
            }
            break;
        case 2:
            if (p->base.reactionTimer == 0) {
                if (p->selected == 0)
                    PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, 8);
                else
                    PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, 8);
                p->base.reactionTimer++;
            }
            if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                u8 next = 3;
                p->base.reactionPhase = next;
                p->base.reactionTimer = 0;
            }
            break;
        case 3:
            p->base.actionFinished = 1;
            break;
    }
}
