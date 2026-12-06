#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

extern u32 gPlayerSlotStatus[4];
void SceneActors_RunStateCallback(void *);

void Vanargand_UpdateStateCallback(struct VanargandPairAttack *p)
{
    u32 m;
    p->finished = 0;
    m = 4;
    if ((m & gPlayerSlotStatus[0]) == 0)
        SceneActors_RunStateCallback(p);
}
