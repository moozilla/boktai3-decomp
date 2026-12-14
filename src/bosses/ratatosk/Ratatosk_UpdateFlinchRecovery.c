#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateFlinchRecovery(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p))
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_FLINCH_RECOVERY);
    if (p->base.actionFinished)
        Ratatosk_StartAction(p, RATATOSK_MODE_COMBAT, 0, RATATOSK_ATTACK_FACE_PLAYER);
    p->base.actionTimer++;
}
