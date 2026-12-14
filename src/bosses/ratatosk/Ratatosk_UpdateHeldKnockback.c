#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateHeldKnockback(struct Ratatosk *actor)
{
    struct Ratatosk *self = actor;
    if (Ratatosk_ConsumeActionEntry(actor))
        Ratatosk_SetAnimation(actor, RATATOSK_MOVE_KNOCKBACK);
    if (!Ratatosk_TestFlags(actor, 1)) {
        self->interval = 1;
        Ratatosk_StartAction(actor, RATATOSK_MODE_COMBAT, 0, RATATOSK_ATTACK_FACE_PLAYER);
    } else
        actor->base.actionTimer++;
}
