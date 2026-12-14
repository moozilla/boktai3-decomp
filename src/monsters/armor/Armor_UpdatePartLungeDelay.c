#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"

void Sound_PlaySongChecked(u32);
void Armor_UpdatePartLunge(struct ArmorLaunchPart *);

void Armor_UpdatePartLungeDelay(struct ArmorLaunchPart *p)
{
    if (--p->timer == 0) {
        p->update = Armor_UpdatePartLunge;
        Sound_PlaySongChecked(0x16A);
    }
}
