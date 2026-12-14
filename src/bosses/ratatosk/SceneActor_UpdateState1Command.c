#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void SceneActor_UpdateState1Command(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p) == TRUE) {
        Ratatosk_SetAnimation(p, 1);
        Trigger_ConsumePending(&p->receiver, 1);
    }
    p->actionTimer++;
}
