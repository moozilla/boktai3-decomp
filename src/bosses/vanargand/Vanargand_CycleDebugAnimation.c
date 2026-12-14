#include "global.h"
#include "engine/input.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Vanargand_CycleDebugAnimation(struct VanargandPairAttack *p)
{
    if (gPadState[0].pressed & SELECT_BUTTON) {
        s32 animation = (p->base.actionState + 1) % 32;
        if (animation == 0)
            animation = 1;
        Vanargand_RequestState(p, animation);
    }
}
