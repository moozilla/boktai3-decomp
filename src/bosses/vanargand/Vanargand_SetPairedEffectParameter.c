#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void Vanargand_SetPairedEffectParameter(struct VanargandAttackPair *pair, u32 value)
{
    pair->halves[1].specialDefense = value;
    pair->halves[0].specialDefense = value;
}
