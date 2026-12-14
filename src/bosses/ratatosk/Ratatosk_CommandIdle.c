#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandIdle(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p) == TRUE) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_IDLE);
        Trigger_ConsumePending(&p->base.messages, 1);
    }
    p->base.actionTimer++;
}
