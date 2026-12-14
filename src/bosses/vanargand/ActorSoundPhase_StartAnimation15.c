#define ActorSoundPhase_SetMode Vanargand_SetPendingCue
#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Anim_SetFrameDurationScale(void *, s32);
void ActorSoundPhase_StartAnimation15(struct VanargandPairAttack *p)
{
    u32 flag = 4;
    p->flags |= flag;
    Vanargand_SetPendingCue(p, 3);
    if (p->stateEntered) {
        p->stateEntered = 0;
        Vanargand_SetOscillation(p, 1, 2);
        SceneActors_StartUnmirroredAnimation(p, &p->animation, p->animationResource, 15, 2, 0);
        Anim_SetFrameDurationScale(&p->animation, 0x80);
    }
}
