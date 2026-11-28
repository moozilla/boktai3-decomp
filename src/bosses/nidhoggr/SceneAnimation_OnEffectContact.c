#include "bosses/nidhoggr/nidhoggr_animation.h"

void PlayerStats_AddContactHundredths(u32, u32, s32);

void SceneAnimation_OnEffectContact(u32 first, u32 second, struct NidhoggrOwnedEffect *effect)
{
    struct Nidhoggr *boss = (struct Nidhoggr *)effect->owner;

    effect->state = 0xff;
    PlayerStats_AddContactHundredths(first, second, boss->optionS);
}
