#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/engine_globals.h"
// confidence=low: facing and active-half mask choose the side for randomized commands 8/11.
void Vanargand_SetPendingCue(void *, u16);
u8 Callback_InvokeActor(void *, void *);
void Vanargand_SetPairedMotionParameter(struct VanargandAttackPair *, u16);
static inline s32 RandomValue(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    {
        u32 offset = gRandomIndex * 2;
        return *(u16 *)(offset + RANDOM_TABLE_ADDR);
    }
}
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Sound_PlaySong(u32);
u32 PairedSceneActor_GetActiveMask(struct VanargandAttackPair *);
static inline u8 preferSecond(struct VanargandPairAttack *p)
{
    u32 direction = p->base.playerBearings[0] - 32;
    u8 result = 1;
    if (direction <= 127)
        result = 0;
    return result;
}
void Vanargand_UpdateSideStrike(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    s32 phase;
    u8 result;
    u32 mask;
    u8 next;
    if (p->lowered == 1) {
        u32 mask = 0x40000;
        p->base.actionFlags |= mask;
    }
    mask = 0x40;
    p->base.actionFlags |= mask;
    result = Callback_InvokeActor(p, p->base.actionTryUpdate);
    if (result)
        return;
    Vanargand_SetPendingCue(p, 0);
    if (p->base.actionChanged) {
        p->base.actionChanged = result;
        p->base.reactionPhase = result;
        p->base.reactionTimer = result;
        Vanargand_SetPairedMotionParameter(p->pair, p->strikeAttack);
    }
    phase = p->base.reactionPhase;
    switch (phase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(p->pair, 3, 7);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = phase;
            }
            break;
        case 1:
            Vanargand_SetPendingCue(p, 2);
            if (p->base.reactionTimer == 0) {
                s32 command;
                u32 active;
                s32 bits = (RandomValue() >> 4) & 3;
                command = 11;
                if (bits)
                    command = 8;
                active = PairedSceneActor_GetActiveMask(p->pair);
                if (!preferSecond(p)) {
                    if (active & 1) {
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, command);
                        p->selectedHalf = 1;
                    } else if (active & 2) {
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, command);
                        p->selectedHalf = 2;
                    } else {
                        p->base.reactionPhase = 2;
                        p->base.reactionTimer = 0;
                        break;
                    }
                } else {
                    if (active & 2) {
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, command);
                        p->selectedHalf = 2;
                    } else if (active & 1) {
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, command);
                        p->selectedHalf = 1;
                    } else {
                        p->base.reactionPhase = 2;
                        p->base.reactionTimer = 0;
                        break;
                    }
                }
                p->base.reactionTimer++;
            }
            if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                Vanargand_SetPairedMotionParameter(self->pair, self->bodyAttack);
                next = 2;
                p->base.reactionPhase = next;
                p->base.reactionTimer = 0;
            }
            break;
        case 2:
            p->base.actionFinished = 1;
            break;
    }
}
