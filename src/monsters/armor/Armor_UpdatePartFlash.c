#include "monsters/armor/armor_part_entry.h"

s32 Sprite_BlinkUntilExpired(u32 *, s32, s32, s32);
void AnimData_SelectPaletteBank(struct SpriteRenderResource *, s32);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void Sound_PlaySongChecked(u32);
void Armor_UpdatePartFlash(struct ArmorLaunchPart *p)
{
    struct ArmorLaunchGroup *parent = p->parent;
    if (ArmorLaunchPart_TakeEntry(p)) {
        p->attackFlags |= 4;
        p->bodyCollider.flags |= CONTACT_COLLIDER_DISABLED;
        p->blinkElapsed = 0;
        p->blinkDuration = 0x14;
        p->update = 0;
    }
    if ((u8)Sprite_BlinkUntilExpired(&p->spriteFlags, p->blinkElapsed++, 10, 30)) {
        AnimData_SelectPaletteBank(p->spriteResource, parent->palette);
        ArmorLaunchPart_QueueAction(p, 0, ARMOR_PART_ACTION_FLASH);
        parent->activeCount--;
    }
    if ((p->blinkElapsed & 7) == 0) {
        struct PackedContactVector a;
        struct PackedContactVector b;
        a = p->attackPosition;
        a.x += 100;
        a.y += 100;
        a.z += 100;
        b.x = 0x50;
        b.y = 0x3C;
        b.z = 0x28;
        SparkParticle_Spawn(&a, 1, &b, 0, 0, 14, 2, 2);
        Sound_PlaySongChecked(0x16E);
    }
}
