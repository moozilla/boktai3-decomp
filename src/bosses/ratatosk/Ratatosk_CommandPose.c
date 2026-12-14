#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandPose(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_POSE);
    }
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages, 1);
    else
        p->base.actionTimer++;
}
