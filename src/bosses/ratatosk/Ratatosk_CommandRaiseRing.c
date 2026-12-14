#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandRaiseRing(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_RAISE_RING);
        Trigger_ConsumePending(&p->base.messages, 1);
    }
    p->base.actionTimer++;
}
