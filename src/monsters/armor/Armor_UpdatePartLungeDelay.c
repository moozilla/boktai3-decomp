#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"

void Sound_PlaySongChecked(u32);
void Armor_UpdatePartLunge(struct Motion0818Object *);

void Armor_UpdatePartLungeDelay(struct Motion0818Object *p)
{
    if (--p->timer == 0) {
        p->callback = Armor_UpdatePartLunge;
        Sound_PlaySongChecked(0x16A);
    }
}
