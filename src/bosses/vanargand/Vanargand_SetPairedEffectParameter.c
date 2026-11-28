#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_SetPairedEffectParameter(struct VanargandAttackPair *pair, u32 value)
{
    pair->halves[1].unknown18A = value;
    pair->halves[0].unknown18A = value;
}
