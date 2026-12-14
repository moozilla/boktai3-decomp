#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_SetPendingCue(void *, s32);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);

void Vanargand_HoldScriptPoseA(struct VanargandPairAttack *p)
{
    u32 m = 4;
    p->base.actionFlags |= m;
    Vanargand_SetPendingCue(p, 1);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->bobFrequency = 0;
        p->bobShift = 0;
        SceneActors_StartUnmirroredAnimation(p, &p->head.animation, p->head.resource, 0xf, 0, 0);
    }
}
