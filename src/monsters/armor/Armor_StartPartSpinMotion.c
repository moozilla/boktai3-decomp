#include "monsters/armor/armor_part_entry.h"
void Armor_BeginPartSpinup(struct ArmorLaunchPart *);
void Armor_StartPartSpinMotion(struct ArmorLaunchPart *part)
{
    if (ArmorLaunchPart_TakeEntry(part))
        part->update = Armor_BeginPartSpinup;
}
