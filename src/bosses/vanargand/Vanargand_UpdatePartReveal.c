#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
u32 Anim_SetSequence(void *, const void *, u32, u32, u32);
void Vanargand_SetPendingCue(void *, u16);
void Vanargand_UpdatePartReveal(struct VanargandPairAttack *p)
{
    u32 mask = 4;
    p->base.actionFlags |= mask;
    Vanargand_SetPendingCue(p, 4);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        p->base.reactionPhase = 0;
        p->base.reactionTimer = 0;
    }
    switch (p->base.reactionPhase) {
        case 0:
            if (++p->base.reactionTimer > 16) {
                p->base.reactionPhase = 1;
                p->base.reactionTimer = 0;
            }
            break;
        case 1:
            if (p->base.reactionTimer == 0) {
                struct VanargandDamagePart *part = &p->part;
                Anim_SetSequence(&part->sequence, part->sequenceResource, 0, 0, 0);
                p->part.animation = 1;
                part->sequenceId = 0;
            }
            if (++p->base.reactionTimer > 15) {
                u8 next = 2;
                p->base.reactionPhase = next;
                p->base.reactionTimer = 0;
                p->base.actionFinished = 1;
            }
            break;
        case 2:
        default:
            break;
    }
}
