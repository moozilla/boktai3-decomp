#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandWhipSpin(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_WHIP_SPIN_CUTSCENE);
    }
    if (p->actionFinished)
        Trigger_ConsumePending(&p->receiver, 1);
}
