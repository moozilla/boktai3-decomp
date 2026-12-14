#include "global.h"
#include "player/slots.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void SceneActors_RunStateCallback(void *);

void Vanargand_RunState(struct VanargandPairAttack *p)
{
    u32 m;
    p->base.actionFinished = 0;
    m = 4;
    if ((m & gPlayerSlotStatus[0]) == 0)
        SceneActors_RunStateCallback(p);
}
