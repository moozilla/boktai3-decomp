#include "monsters/armor/armor_part_entry.h"
void Armor_InitPartOrbitTimer(struct ArmorLaunchPart *);
void Armor_UpdatePartBobbing(void *);

void Armor_StartPartOrbitMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeEntry(part))
        part->update = Armor_InitPartOrbitTimer;
    Armor_UpdatePartBobbing(part);
}
