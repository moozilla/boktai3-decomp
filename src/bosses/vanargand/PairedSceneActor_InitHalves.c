#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void VanargandCombat_InitializeCollider(struct PairedSceneHalf *, s32, s32, s32);

void PairedSceneActor_InitHalves(struct VanargandAttackPair *pair, s32 angle, s32 scale,
                                 s32 maxHealth, s32 power, s32 force, s32 value, s32 damageShift,
                                 s32 fieldB0)
{
    s32 i;
    for (i = 0; i < 2; i++) {
        s32 offset = angle & 0x7f;
        if (i == 1)
            pair->halves[i].heading = (0xa0 + offset) & 0xff;
        else
            pair->halves[i].heading = (0xa0 - offset) & 0xff;
        pair->halves[i].scale = scale;
        pair->halves[i].active = power;
        VanargandCombat_InitializeCollider(&pair->halves[i], power, force, value);
        pair->halves[i].damageShift = damageShift;
        pair->halves[i].maxHealth = maxHealth;
        pair->halves[i].burstKind = fieldB0;
    }
}
