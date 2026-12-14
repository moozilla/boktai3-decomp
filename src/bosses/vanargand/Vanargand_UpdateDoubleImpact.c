#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
// confidence=low: paired commands and positive-counter checks appear to gate a charged attack.
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
u8 Callback_InvokeActor(void *, void *);
void Vanargand_SetPairedMotionParameter(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Sound_PlaySong(u32);
void Vanargand_UpdateDoubleImpact(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    if (p->lowered == 1) {
        VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_CIRCLE_PLAYER);
    }
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_NO_DAMAGE);
    Vanargand_SetPendingCue(p, 1);
    if (Callback_InvokeActor(p, p->callback))
        return;
    if (p->stateEntered) {
        p->stateEntered = 0;
        VanargandPairAttack_EnterPhase(p, 0);
        p->repeats = 0;
    }
    switch (p->phase) {
        case 0:
            if (p->timer == 0) {
                SceneActors_StartUnmirroredAnimation(p, &self->head.animation, self->head.resource, 4, 1, 0);
                Sound_PlaySong(0x586);
                p->timer++;
            }
            self->delay = 2;
            if (p->animationCompletions > 3) {
                VanargandPairAttack_EnterPhase(p, 1);
            }
            break;
        case 1:
            if (p->timer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 0x13);
                p->timer++;
            }
            if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                VanargandPairAttack_EnterPhase(p, 2);
            }
            break;
        case 2:
            if (p->timer == 0) {
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 0xC);
                p->timer++;
            }
            if (PairedSceneActor_AreSelectedHalvesFinished(self->pair)) {
                struct VanargandAttackPair *pair;
                u32 firstState, secondState;
                pair = Vanargand_GetAttackPair(self);
                firstState = pair->halves[0].requestedState;
                secondState = Vanargand_HalfState(pair, 1);
                if (ScenePair_CountPositiveCounters(pair) == 2 && firstState == 0xC &&
                    secondState == 0xC)
                    self->flash = 60;
                VanargandPairAttack_EnterPhase(p, 3);
            }
            break;
        case 3:
            if (p->timer == 0)
                PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 0x17);
            if (++p->timer > 119) {
                VanargandPairAttack_EnterPhase(p, 4);
            }
            break;
        case 4:
            p->finished = 1;
            break;
    }
}
