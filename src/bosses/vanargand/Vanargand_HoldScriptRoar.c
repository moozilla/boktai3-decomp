#define ActorSoundPhase_SetMode Vanargand_SetPendingCue
#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void Vanargand_SetPendingCue(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Sound_PlaySong(u32);
void Vanargand_HoldScriptRoar(struct VanargandPairAttack *p)
{
    u32 flag = 4;
    p->base.actionFlags |= VANARGAND_FLAG_INVULNERABLE;
    Vanargand_SetPendingCue(p, 3);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->bobFrequency = 4;
        p->bobShift = flag;
        SceneActors_StartUnmirroredAnimation(p, &p->head.animation, p->head.resource, 4, 1, 0);
        Sound_PlaySong(0x586);
    }
    p->delay = 2;
}
