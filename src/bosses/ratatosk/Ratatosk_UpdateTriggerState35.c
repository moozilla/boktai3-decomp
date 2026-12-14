#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_UpdateTriggerState35(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, 0x23);
    }
    if (p->actionFinished)
        Trigger_ConsumePending(&p->receiver, 1);
}
