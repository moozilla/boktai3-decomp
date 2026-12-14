#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandFadeShakeThenIdle(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_FADE_SHAKE);
        Trigger_ConsumePending(&p->receiver, 1);
    }
    if (p->actionFinished) {
        Ratatosk_StartAction(p, RATATOSK_MODE_SCRIPTED, 0, RATATOSK_SCRIPTED_IDLE);
        Trigger_ConsumePending(&p->receiver, 1);
    } else
        p->actionTimer++;
}
