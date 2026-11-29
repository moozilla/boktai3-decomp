#include "monsters/armor/spinning_approach_chain.h"

void Sound_PlaySongChecked(u32);

void Armor_OnPartStateSound(u32 a, u32 b, struct Motion0818Object *p)
{
    if (p->byte11F == 6) {
        Sound_PlaySongChecked(0x1E4);
    }
}
