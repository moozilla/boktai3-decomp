#include "global.h"
#include "monsters/statue.h"
// Counts down recoveryTimer then restarts the idle sequence and returns to Statue_UpdateAttack

s32 Anim_RestartSequence(void *, void *, u32, u32, u32);
s32 Statue_UpdateAttack(struct Statue *);

s32 Statue_UpdateRecovery(struct Statue *statue)
{
    if (statue->recoveryTimer > 0) {
        statue->recoveryTimer--;
    } else {
        Anim_RestartSequence(&statue->sequence, statue->resource, 0, statue->facing, 0);
        statue->update = Statue_UpdateAttack;
    }
    return 0;
}
