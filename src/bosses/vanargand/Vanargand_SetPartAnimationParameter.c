#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_SetPartAnimationParameter(struct VanargandAttackPair *pair, u32 value)
{
    if (pair) {
        pair->halves[0].unknownB2 = value;
        pair->halves[1].unknownB2 = value;
    }
}
