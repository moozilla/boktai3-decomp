#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateFlinch(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p))
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_FLINCH);
    p->base.actionTimer++;
}
