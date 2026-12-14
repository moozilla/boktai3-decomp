#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_SetPartTrail(struct VanargandAttackPair *pair, u32 value)
{
    if (pair) {
        pair->halves[0].trailEnabled = value;
        pair->halves[1].trailEnabled = value;
    }
}
