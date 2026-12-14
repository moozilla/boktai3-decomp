#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Sound_PlaySongChecked(s32);
void Armor_UpdatePartStretch(void);
void Armor_BeginPartStretch(struct ArmorLaunchPart *p)
{
    p->rotation = 0x80;
    p->stretchX = 0x7f;
    p->stretchY = 1;
    p->stretchDeltaX = 0xf8;
    p->stretchDeltaY = 0x10;
    p->update = Armor_UpdatePartStretch;
    Sound_PlaySongChecked(0x16d);
}
