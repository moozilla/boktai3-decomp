#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandIdleEightWay(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_IDLE_EIGHT_WAY);
        Trigger_ConsumePending(&p->base.messages, 1);
    }
    p->base.actionTimer++;
}
