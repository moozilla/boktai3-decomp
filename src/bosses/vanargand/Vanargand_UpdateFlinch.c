#define ActorSoundPhase_SetMode Vanargand_SetPendingCue
#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Vanargand_UpdateFlinch(struct VanargandPairAttack *p)
{
    void *animation = &p->head.animation;
    u32 mask = 5;
    p->flags = (p->flags | mask) | 0x40;
    Vanargand_SetPendingCue(p, 3);
    if (p->stateEntered) {
        p->stateEntered = 0;
        SceneActors_StartUnmirroredAnimation(p, animation, p->head.resource, 4, 3, 4);
        p->delay = 8;
    }
}
