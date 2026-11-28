#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_SetPairedMotionParameter(struct VanargandAttackPair *pair, u32 value)
{
    pair->halves[0].bodyCollider.unknown3C = value;
    pair->halves[1].bodyCollider.unknown3C = value;
}
