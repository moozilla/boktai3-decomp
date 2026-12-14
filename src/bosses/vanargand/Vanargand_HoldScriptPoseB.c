#define ActorSoundPhase_SetMode Vanargand_SetPendingCue
#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Anim_SetFrameDurationScale(void *, s32);
void Vanargand_HoldScriptPoseB(struct VanargandPairAttack *p)
{
    u32 flag = 4;
    p->base.actionFlags |= flag;
    Vanargand_SetPendingCue(p, 3);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Vanargand_SetOscillation(p, 1, 2);
        SceneActors_StartUnmirroredAnimation(p, &p->head.animation, p->head.resource, 15, 2, 0);
        Anim_SetFrameDurationScale(&p->head.animation, 0x80);
    }
}
