#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandTwirl(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_TWIRL);
    }
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages, 1);
    else
        p->base.actionTimer++;
}
