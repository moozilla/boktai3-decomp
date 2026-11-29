#include "global.h"
#include "monsters/dragon_puppy.h"

s32 Mod(s32, s32);
void sub_0820B034(void *);
void DragonPuppy_UpdateAttackRecovery(void);

u32 DragonPuppy_UpdateAttackTiming(struct DragonPuppy *puppy)
{
    if (puppy->attackSchedule) {
        if ((s32)puppy->ticks > puppy->attackTimes[puppy->attackIndex]) {
            sub_0820B034(puppy);
            Anim_SetSequence(&puppy->animation, puppy->deathAnimation, 4, puppy->deathVariant, 0);
            puppy->unknown12C = 30;
            puppy->update = DragonPuppy_UpdateAttackRecovery;
            puppy->ticks = 0;
            puppy->attackIndex++;
            if (puppy->attackIndex > puppy->attackCount - 1)
                puppy->attackIndex = 0;
        }
    } else {
        s32 value = Mod(puppy->ticks, puppy->attackInterval);
        if (!value) {
            sub_0820B034(puppy);
            Anim_SetSequence(&puppy->animation, puppy->deathAnimation, 4, puppy->deathVariant,
                             value);
            puppy->unknown12C = 30;
            puppy->ticks = value;
            puppy->update = DragonPuppy_UpdateAttackRecovery;
        }
    }
}
