#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandShakeThenStand(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p))
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_SHAKE);
    if (p->base.actionFinished) {
        Ratatosk_StartAction(p, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_STAND);
        Trigger_ConsumePending(&p->base.messages, 1);
    } else
        p->base.actionTimer++;
}
