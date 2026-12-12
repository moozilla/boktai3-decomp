#include "global.h"
#include "engine/video/anim_sprite.h"

/* Redraws the lens and frame icons, showing equipped entries */

struct Slot {
    u8 v : 8;
} __attribute__((packed));
struct Menu {
    u8 pad0[0xA4];
    u8 resource[0x17E0 - 0xA4];
    struct AnimSprite widgets[20];
    u8 pad1[0x4D80 - 0x17E0 - 20 * 0x60];
    struct Slot lensSlots[8];
    struct Slot frameSlots[8];
};
s32 Lens_GetInventorySlot(s32);
s32 Lens_IsInventorySlotEquipped(s32);
s32 Frame_GetAction(s32);
s32 Frame_IsInventorySlotEquipped(s32);
s32 Anim_LoadKeyframe(void *, void *, u16, u8);
void PauseMenu_SetSpritePalette(void *, u16);
void PauseMenu_ClearSpriteFlags(void *, s32, u32);
void PauseMenu_AddSpriteFlags(void *, s32, u32);
void PauseMenu_SetSpritePosition(void *, s32, s32, s32);

void PauseMenu_RefreshLensAndFrameIcons(struct Menu *p)
{
    s32 n;
    s32 i;
    struct AnimSprite *w;
    s32 slot;

    {
        s32 j;
        for (j = 0; j < 8; j++) {
            p->lensSlots[j].v |= 0xff;
            p->frameSlots[j].v |= 0xff;
        }
    }
    i = n = 0;
    w = &p->widgets[0];
    for (; i <= 7; w++, i++) {
        slot = Lens_GetInventorySlot(i);
        if (slot < 0) {
            w->flags |= 1;
            continue;
        }
        w->flags &= ~1;
        Anim_LoadKeyframe(w, p->resource, slot + 0xe7, 0);
        PauseMenu_SetSpritePalette(w, 0x373);
        if (Lens_IsInventorySlotEquipped(i)) {
            PauseMenu_ClearSpriteFlags(p, n + 0x1e, 1);
            PauseMenu_SetSpritePosition(p, n + 0x1e, w->position.x, w->position.y);
            p->lensSlots[n].v = i;
            n++;
        }
    }
    for (; n <= 7; n++)
        PauseMenu_AddSpriteFlags(p, n + 0x1e, 1);
    i = n = 0;
    w = &p->widgets[8];
    for (; i <= 11; w++, i++) {
        slot = Frame_GetAction(i);
        if (slot == 0) {
            w->flags |= 1;
            continue;
        }
        w->flags &= ~1;
        Anim_LoadKeyframe(w, p->resource, slot + 0xd9, 0);
        PauseMenu_SetSpritePalette(w, 0x373);
        if (Frame_IsInventorySlotEquipped(i)) {
            PauseMenu_ClearSpriteFlags(p, n + 0x26, 1);
            PauseMenu_SetSpritePosition(p, n + 0x26, w->position.x, w->position.y);
            p->frameSlots[n].v = i;
            n++;
        }
    }
    for (; n <= 7; n++)
        PauseMenu_AddSpriteFlags(p, n + 0x26, 1);
}
