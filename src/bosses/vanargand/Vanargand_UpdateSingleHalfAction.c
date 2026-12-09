#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/engine.h"
#include "engine/ram.h"
// applies state 1 to one half (random when both are active otherwise the other half) then waits until the selected halves finish; sibling of the Vanarga

struct VanargandHalfChoices {
    u32 masks[2];
};
extern const struct VanargandHalfChoices Vanargand_SingleHalfChoices;
static inline s32 RandomValue(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    return *(u16 *)(gRandomIndex * 2 + RANDOM_TABLE_ADDR);
}
void Vanargand_SetPendingCue(void *, u16);
u32 PairedSceneActor_GetActiveMask(struct VanargandAttackPair *);

void Vanargand_UpdateSingleHalfAction(struct VanargandPairAttack *p)
{
    u32 mask = 4;
    p->flags |= mask;
    Vanargand_SetPendingCue(p, 1);
    if (p->pending) {
        p->pending = 0;
        p->phase = 0;
        p->timer = 0;
    }
    switch (p->phase) {
        case 0:
            if (p->timer == 0) {
                struct VanargandHalfChoices choices;
                switch ((s32)PairedSceneActor_GetActiveMask(p->pair)) {
                    case 0:
                        choices = Vanargand_SingleHalfChoices;
                        PairedSceneActor_ApplyToSelectedHalves(
                            p->pair, choices.masks[(RandomValue() >> 4) & 1], 1);
                        break;
                    case 1:
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 2, 1);
                        break;
                    case 2:
                        PairedSceneActor_ApplyToSelectedHalves(p->pair, 1, 1);
                        break;
                }
                p->timer++;
            } else if (PairedSceneActor_AreSelectedHalvesFinished(p->pair)) {
                p->phase = 1;
                p->timer = 0;
            }
            break;
        case 1:
            p->finished = 1;
            break;
    }
}
