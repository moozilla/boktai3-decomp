#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"

void PairedSceneActor_SetResetValues(struct VanargandAttackPair *pair, s32 second, s32 first)
{
    s32 i;
    if (pair) {
        pair->halves[1].maxHealth = second;
        pair->halves[0].maxHealth = first;
        for (i = 0; i < 2; i++) {
            struct PairedSceneHalf *half = &pair->halves[i];
            if (half->health > 0)
                half->health = half->maxHealth;
        }
    }
}
