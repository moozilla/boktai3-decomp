#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateTaunt(struct Ratatosk *p)
{
    struct Ratatosk *actor = p;
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(actor, RATATOSK_MOVE_WHIP_SPIN);
        Sound_PlaySong(0x559);
    }
    if (actor->base.actionFinished)
        p->sequenceDone = 1;
}
