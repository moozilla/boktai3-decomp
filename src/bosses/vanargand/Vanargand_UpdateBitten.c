#define ActorSoundPhase_SetMode Vanargand_SetPendingCue
#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Vanargand_UpdateBitten(struct VanargandPairAttack *p)
{
    void *animation = &p->head.animation;
    u32 mask = 5;
    p->base.actionFlags = (p->base.actionFlags | mask) | 0x40;
    Vanargand_SetPendingCue(p, 3);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartUnmirroredAnimation(p, animation, p->head.resource, 4, 3, 4);
        p->delay = 8;
    }
}
