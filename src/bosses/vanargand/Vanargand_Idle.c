#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_SetPendingCue(struct VanargandPairAttack *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
s32 Callback_InvokeActor(void *, void *);

void Vanargand_Idle(struct VanargandPairAttack *boss)
{
    u32 flag = 0x40;

    boss->base.actionFlags |= flag;
    Vanargand_SetPendingCue(boss, 0);
    if (boss->base.actionChanged) {
        boss->base.actionChanged = 0;
        SceneActors_StartUnmirroredAnimation(boss, &boss->head.animation, boss->head.resource, 2, 1, 4);
        PairedSceneActor_ApplyToSelectedHalves(boss->pair, 3, 2);
    }
    Callback_InvokeActor(boss, boss->base.actionTryUpdate);
}
