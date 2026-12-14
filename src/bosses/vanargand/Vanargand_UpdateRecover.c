#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Vanargand_SetPendingCue(void *, u16);
void Vanargand_UpdateRecover(struct VanargandPairAttack *p, s32 frame)
{
    struct AnimSprite *anim = &p->head.animation;
    u8 phase;
    u16 v;
    u32 mask;
    Vanargand_SetPendingCue(p, 3);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->delay = 16;
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
    }
    phase = p->base.reactionPhase;
    switch (phase) {
        case 0:
            if (frame == 16)
                SceneActors_StartUnmirroredAnimation(p, anim, p->head.resource, 15, 2, 4);
            if (frame > 16 && p->base.animationFinished) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = phase;
                v = 4;
                p->bobFrequency = 4;
                p->bobShift = v;
                return;
            }
            break;
        case 1:
            p->base.actionFinished = phase;
            return;
    }
    mask = 5;
    p->base.actionFlags |= mask;
}
