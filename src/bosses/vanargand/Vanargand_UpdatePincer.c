#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
u8 Callback_InvokeActor(void *, void *);
void Vanargand_SetPairedMotionParameter(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Sound_PlaySong(u32);
void Vanargand_UpdatePincer(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_NO_DAMAGE);
    Vanargand_SetPendingCue(p, 0);
    if (p->lowered == 1) {
        VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_CIRCLE_PLAYER);
    }
    if (Callback_InvokeActor(p, p->base.actionTryUpdate))
        return;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        VanargandPairAttack_EnterPhase(p, 0);
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (p->base.reactionTimer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 3);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                VanargandPairAttack_EnterPhase(p, 1);
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 4);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                VanargandPairAttack_EnterPhase(p, 2);
            }
            break;
        case 2:
            if (p->base.reactionTimer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 5);
                if (ScenePair_CountPositiveCounters(self->pair) == 2)
                    Vanargand_SetPairedMotionParameter(self->pair, self->pincerAttack);
                else
                    Vanargand_SetPairedMotionParameter(self->pair, self->strikeAttack);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                struct VanargandAttackPair *pair;
                u32 firstState, secondState;
                pair = Vanargand_GetAttackPair(self);
                firstState = pair->halves[0].requestedState;
                secondState = Vanargand_HalfState(pair, 1);
                if (ScenePair_CountPositiveCounters(pair) == 2 && firstState == 5 &&
                    secondState == 5)
                    self->flash = 60;
                VanargandPairAttack_EnterPhase(p, 3);
            }
            break;
        case 3:
            if (p->base.reactionTimer == 0) {
                if (Vanargand_HalfState(self->pair, 0) == 5)
                    PairedSceneActor_ApplyToSelectedHalves(self->pair, 1, 6);
                if ((self->pair->halves[1].requestedState) == 5)
                    PairedSceneActor_ApplyToSelectedHalves(self->pair, 2, 6);
                p->base.reactionTimer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                VanargandPairAttack_EnterPhase(p, 4);
            }
            break;
        case 4:
            p->base.actionFinished = 1;
            break;
    }
}
