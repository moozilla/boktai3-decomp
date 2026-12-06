#include "global.h"
#include "monsters/dragon_puppy.h"

s32 Mod(s32, s32);
void DragonPuppy_FireProjectile(void *);
void DragonPuppy_UpdateAttackRecovery(void);

u32 DragonPuppy_UpdateAttackTiming(struct DragonPuppy *puppy)
{
    if (puppy->attackSchedule) {
        if ((s32)puppy->ticks > puppy->attackTimes[puppy->attackIndex]) {
            DragonPuppy_FireProjectile(puppy);
            Anim_SetSequence(&puppy->animation, puppy->animationResource, 4, puppy->facing, 0);
            puppy->unknown12C = 30;
            puppy->update = DragonPuppy_UpdateAttackRecovery;
            puppy->ticks = 0;
            puppy->attackIndex++;
            if (puppy->attackIndex > puppy->attackCount - 1)
                puppy->attackIndex = 0;
        }
    } else {
        if (!Mod(puppy->ticks, puppy->attackInterval)) {
            DragonPuppy_FireProjectile(puppy);
            Anim_SetSequence(&puppy->animation, puppy->animationResource, 4, puppy->facing, 0);
            puppy->unknown12C = 30;
            puppy->ticks = 0;
            puppy->update = DragonPuppy_UpdateAttackRecovery;
        }
    }
}
