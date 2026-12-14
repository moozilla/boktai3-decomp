#include "monsters/armor/armor_part_entry.h"
#include "engine/engine.h"
#include "engine/ram.h"
extern s16 gSineTable[];
s32 Div(s32, s32);
void Armor_BeginPartStretch(struct ArmorLaunchPart *);
void Armor_InitPartStretch(struct ArmorLaunchPart *p)
{
    if (ArmorLaunchPart_TakeEntry(p)) {
        struct ArmorLaunchGroup *parent = p->parent;
        s32 choice;
        p->health = parent->initialHealth;
        p->angle = parent->baseAngle + Div(256, parent->count) * p->index;
        p->position.x = parent->position.x + Div(gSineTable[(p->angle + 64) & 255] * 200, 4096);
        p->position.y = parent->position.y + 220;
        p->position.z = parent->position.z + Div(gSineTable[p->angle] * 200, 4096);
        p->spriteFlags &= ~1;
        p->rotation = 128;
        p->stretchX = 127;
        p->stretchY = 1;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        choice = *(const u16 *)((gRandomIndex * 2) + (u32)gRandomTable);
        choice &= 1;
        p->turnDirection = choice ? 1 : -1;
        p->bodyCollider.flags &= ~CONTACT_COLLIDER_DISABLED;
        p->attackFlags &= ~4;
        p->bodyCollider.contactFlags = 16;
        p->attackContactFlags = 16;
        p->update = Armor_BeginPartStretch;
    }
}
