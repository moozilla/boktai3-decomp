#include "monsters/armor/armor_ai.h"
#include "monsters/armor/spinning_approach_chain.h"

void Sound_PlaySongChecked(u32);

/* Attack collider callback: a falling part that hits plays its landing sound. */
void Armor_OnPartStateSound(struct ContactCollider *collider, struct ContactCollider *other,
                            struct ArmorLaunchPart *p)
{
    if (p->action == ARMOR_PART_ACTION_DESCENT) {
        Sound_PlaySongChecked(0x1E4);
    }
}
