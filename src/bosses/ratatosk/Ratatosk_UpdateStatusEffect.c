#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void SceneActors_ConfigureEffect(u8 *, unsigned, int, int);

void Ratatosk_UpdateStatusEffect(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p))
        SceneActors_ConfigureEffect((u8 *)p, 5, p->base.actionTimer, 120);
    if (p->base.actionFinished)
        Ratatosk_StartAction(p, RATATOSK_MODE_COMBAT, 0, RATATOSK_ATTACK_FACE_PLAYER);
    p->base.actionTimer++;
}
