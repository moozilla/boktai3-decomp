#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_SetPartAnimationParameter(struct VanargandAttackPair *pair, u32 value)
{
    if (pair) {
        pair->halves[0].fieldB2 = value;
        pair->halves[1].fieldB2 = value;
    }
}
