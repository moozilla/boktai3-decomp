#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandAppearThenIdle(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_APPEAR);
    }
    if (p->actionFinished) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_IDLE);
        Trigger_ConsumePending(&p->receiver, 1);
    } else
        p->actionTimer++;
}
