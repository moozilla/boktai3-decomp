#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_CommandGesture(struct Ratatosk *actor)
{
    struct Ratatosk *p = (struct Ratatosk *)actor;
    if (Ratatosk_ConsumeActionEntry(actor))
        Ratatosk_SetAnimation(actor, RATATOSK_MOVE_GESTURE);
    if (actor->base.actionFinished) {
        if (p->stateParameter == 0)
            Ratatosk_SetAnimation(actor, RATATOSK_MOVE_IDLE);
        Trigger_ConsumePending(&actor->base.messages, 1);
    } else
        actor->base.actionTimer++;
}
