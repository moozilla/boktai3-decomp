#include "global.h"
#include "monsters/armor/armor_part_queue.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
void Armor_UpdatePartOrbit(void);
void Armor_InitPartOrbitTimer(struct ArmorLaunchPart *p)
{
    u16 random;
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    random = *(gRandomTable + gRandomIndex);
    p->timer = (random & 0x40) + 0x1e;
    p->update = Armor_UpdatePartOrbit;
}
