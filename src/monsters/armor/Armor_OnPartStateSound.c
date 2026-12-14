#include "monsters/armor/armor_ai.h"
#include "monsters/armor/spinning_approach_chain.h"

void Sound_PlaySongChecked(u32);

void Armor_OnPartStateSound(u32 a, u32 b, struct Motion0818Object *p)
{
    if (p->action == ARMOR_ACTION_SWING) {
        Sound_PlaySongChecked(0x1E4);
    }
}
